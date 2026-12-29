/*
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "qemu/osdep.h"
#include "libqtest.h"
#include "libqos/fw_cfg.h"
#include "libqos/pci.h"
#include "libqos/pci-pc.h"
#include "libqos/qos-iommu-testdev.h"
#include "hw/i386/amd_iommu.h"
#include "hw/pci/pci_regs.h"
#include "qemu/bswap.h"

#define CMDBUF_ADDR       0x200000
#define CMDBUF_LEN_FIELD  8
#define CMDBUF_ENTRIES    (1U << CMDBUF_LEN_FIELD)

/*
 * x-slot-alias test: a card with five functions, each with tables and a target
 * page of its own.  Function 4 is a conventional bridge.
 */
#define EMPTY_BUS         1
#define CARD_BUS          2
#define BRIDGE_BUS        3
#define BRIDGE_FN         4
#define DEVID(bus, fn)    ((bus) << 8 | (fn))
#define DEVTAB_ADDR       0x300000
#define DEVTAB_PAGES      5
#define PT_ADDR(fn)       (0x400000 + (fn) * 0x1000)
#define TARGET_ADDR(fn)   (0x500000 + (fn) * 0x1000)
#define INTTAB_ADDR(fn)   (0x600000 + (fn) * 0x1000)
#define VECTOR(fn, data)  (0x40 + (fn) * 0x10 + (data))
#define DMA_IOVA          0x10000
#define MSI_ADDR          0xfee00000
#define EDU_RAISE_IRQ     0x60

#define ACPI_TABLES_SIZE  0x20000

static inline uint64_t amdvi_reg_readq(QTestState *s, uint64_t offset)
{
    return qtest_readq(s, AMDVI_BASE_ADDR + offset);
}

static inline void amdvi_reg_writeq(QTestState *s, uint64_t offset,
                                    uint64_t val)
{
    qtest_writeq(s, AMDVI_BASE_ADDR + offset, val);
}

static void test_cmdbuf_head_wrap(void)
{
    QTestState *s;
    uint64_t head;
    int i;
    /* 16 bytes per command */
    struct {
        uint64_t qw0;
        uint64_t qw1;
    } cmdbuf[CMDBUF_ENTRIES];

    if (!qtest_has_machine("q35")) {
        g_test_skip("q35 machine not available");
        return;
    }

    s = qtest_init("-M q35 -device amd-iommu");

    /* fill the command buffer with COMPLETION_WAIT (no-op) commands */
    for (i = 0; i < CMDBUF_ENTRIES; i++) {
        cmdbuf[i].qw0 = (uint64_t)AMDVI_CMD_COMPLETION_WAIT << 60;
        cmdbuf[i].qw1 = 0;
    }
    qtest_memwrite(s, CMDBUF_ADDR, cmdbuf, sizeof(cmdbuf));

    /* point the IOMMU at the command buffer and set its length */
    amdvi_reg_writeq(s, AMDVI_MMIO_COMMAND_BASE,
                     CMDBUF_ADDR | ((uint64_t)CMDBUF_LEN_FIELD << 56));

    /* enable the IOMMU and its command buffer processor */
    amdvi_reg_writeq(s, AMDVI_MMIO_CONTROL,
                     AMDVI_MMIO_CONTROL_AMDVIEN | AMDVI_MMIO_CONTROL_CMDBUFLEN);

    /* advance tail to the last entry, consuming all but the final entry */
    amdvi_reg_writeq(s, AMDVI_MMIO_COMMAND_TAIL,
                     (CMDBUF_ENTRIES - 1) * AMDVI_COMMAND_SIZE);

    /* wrap tail to 0, consuming the final entry and completing the buffer */
    amdvi_reg_writeq(s, AMDVI_MMIO_COMMAND_TAIL, 0);

    /* after consuming all entries the IOMMU must wrap CmdHeadPtr to 0 */
    head = amdvi_reg_readq(s, AMDVI_MMIO_COMMAND_HEAD);
    g_assert((head & AMDVI_MMIO_CMDBUF_HEAD_MASK) == 0);

    qtest_quit(s);
}

/* Give a function a page table and an interrupt table of its own */
static void set_up_function(QTestState *s, int fn)
{
    uint64_t entry = DEVTAB_ADDR +
                     DEVID(CARD_BUS, fn) * AMDVI_MMIO_DEVTAB_ENTRY_SIZE;
    uint64_t perm = AMDVI_DEV_PERM_READ | AMDVI_DEV_PERM_WRITE;
    uint64_t cmd = CMDBUF_ADDR + fn * AMDVI_COMMAND_SIZE;
    int data;

    qtest_writeq(s, PT_ADDR(fn) + (DMA_IOVA >> 12) * 8,
                 TARGET_ADDR(fn) | perm | AMDVI_DEV_VALID);
    for (data = 0; data <= BRIDGE_FN; data++) {
        qtest_writel(s, INTTAB_ADDR(fn) + data * 4,
                     VECTOR(fn, data) << 16 | AMDVI_IR_REMAP_ENABLE);
    }

    /* one level of page table, 256 interrupts */
    qtest_writeq(s, entry, PT_ADDR(fn) | perm | 1 << AMDVI_DEV_MODE_RSHIFT |
                 AMDVI_DEV_TRANSLATION_VALID | AMDVI_DEV_VALID);
    qtest_writeq(s, entry + 8, fn + 1);     /* domain ID */
    qtest_writeq(s, entry + 16, INTTAB_ADDR(fn) | 8 << 1 |
                 (uint64_t)AMDVI_IR_INTCTL_REMAP << AMDVI_IR_INTCTL_SHIFT |
                 AMDVI_IR_REMAP_ENABLE);

    qtest_writeq(s, cmd, (uint64_t)AMDVI_CMD_INVAL_DEVTAB_ENTRY << 60 |
                 DEVID(CARD_BUS, fn));
    qtest_writeq(s, cmd + 8, 0);
    amdvi_reg_writeq(s, AMDVI_MMIO_COMMAND_TAIL,
                     (fn + 1) * AMDVI_COMMAND_SIZE);
}

/* Give a bridge its bus numbers and a window of the PCI memory */
static void set_up_bridge(QPCIBus *bus, uint16_t devid, uint8_t secondary,
                          uint8_t subordinate, uint16_t base, uint16_t limit)
{
    QPCIDevice *dev = qpci_device_find(bus, devid);

    g_assert_nonnull(dev);
    qpci_config_writeb(dev, PCI_PRIMARY_BUS, devid >> 8);
    qpci_config_writeb(dev, PCI_SECONDARY_BUS, secondary);
    qpci_config_writeb(dev, PCI_SUBORDINATE_BUS, subordinate);
    qpci_config_writew(dev, PCI_MEMORY_BASE, base);
    qpci_config_writew(dev, PCI_MEMORY_LIMIT, limit);
    qpci_device_enable(dev);
    g_free(dev);
}

/*
 * Read the IVRS table as a guest does: the requester ID that each device ID
 * uses, or -1 if the table does not list the device ID.
 */
static int *read_ivrs(QTestState *s)
{
    g_autofree uint8_t *tables = g_malloc(ACPI_TABLES_SIZE);
    QFWCFG *fw_cfg = pc_fw_cfg_init(s);
    size_t size = qfw_cfg_get_file(fw_cfg, "etc/acpi/tables", tables,
                                   ACPI_TABLES_SIZE);
    int *ids = g_new(int, 1 << 16);
    uint8_t *entry, *end;
    int first = 0, target = -1;

    pc_fw_cfg_uninit(fw_cfg);
    g_assert_cmpuint(size, <=, ACPI_TABLES_SIZE);
    memset(ids, 0xff, sizeof(*ids) << 16);

    for (entry = tables; memcmp(entry, "IVRS", 4); entry++) {
        g_assert(entry + 48 < tables + size);
    }

    /* the first IVHD block, its entries start after 24 bytes */
    entry += 48;
    g_assert_cmphex(entry[0], ==, 0x10);
    end = entry + lduw_le_p(entry + 2);
    for (entry += 24; entry < end; entry += entry[0] & 0x40 ? 8 : 4) {
        int devid = lduw_le_p(entry + 1);

        switch (entry[0]) {
        case 0x02: /* Select */
            ids[devid] = devid;
            break;
        case 0x42: /* Alias Select */
            ids[devid] = lduw_le_p(entry + 5);
            break;
        case 0x03: /* Start of Range */
            first = devid;
            target = -1;
            break;
        case 0x43: /* Alias Start of Range */
            first = devid;
            target = lduw_le_p(entry + 5);
            break;
        case 0x04: /* End of Range */
            for (; first <= devid; first++) {
                ids[first] = target < 0 ? first : target;
            }
            break;
        }
    }
    return ids;
}

/*
 * By default every function of the card uses its own tables, and the device
 * behind the bridge uses those of the bridge.  With x-slot-alias=on all of
 * them use those of function 0, and the guest is told so.
 */
static void test_slot_alias(const void *opaque)
{
    static const struct {
        uint16_t devid;
        int fn;         /* whose tables it uses by default */
        bool msi;       /* edu raises an MSI, iommu-testdev does DMA */
    } devs[] = {
        { DEVID(CARD_BUS, 0), 0, false },
        { DEVID(CARD_BUS, 1), 1, false },
        { DEVID(CARD_BUS, 2), 2, true },
        { DEVID(CARD_BUS, 3), 3, true },
        { DEVID(BRIDGE_BUS, QPCI_DEVFN(1, 0)), BRIDGE_FN, false },
        { DEVID(BRIDGE_BUS, QPCI_DEVFN(2, 0)), BRIDGE_FN, true },
    };
    bool alias = GPOINTER_TO_INT(opaque);
    g_autoptr(GString) irr = g_string_new("IRR\t ");
    g_autofree char *lapic = NULL;
    g_autofree int *ivrs = NULL;
    uint16_t window;
    QTestState *s;
    QPCIBus *bus;
    int i;

    if (!qtest_has_machine("q35") || !qtest_has_device("pcie-root-port") ||
        !qtest_has_device("pci-bridge") || !qtest_has_device("edu") ||
        !qtest_has_device("iommu-testdev")) {
        g_test_skip("q35, pcie-root-port, pci-bridge, edu or iommu-testdev "
                    "not available");
        return;
    }

    s = qtest_initf("-M q35 -nodefaults "
                    "-device amd-iommu,dma-remap=on,x-slot-alias=%s "
                    "-device pcie-root-port,bus=pcie.0,addr=2.0,chassis=1 "
                    "-device pcie-root-port,id=rp,bus=pcie.0,addr=3.0,chassis=2 "
                    "-device iommu-testdev,bus=rp,addr=0.0,multifunction=on "
                    "-device iommu-testdev,bus=rp,addr=0.1 "
                    "-device edu,bus=rp,addr=0.2 -device edu,bus=rp,addr=0.3 "
                    "-device pci-bridge,id=br,bus=rp,addr=0.4,chassis_nr=3 "
                    "-device iommu-testdev,bus=br,addr=1.0 "
                    "-device edu,bus=br,addr=2.0",
                    alias ? "on" : "off");

    /* 5 MiB for the BARs of the card, the last two are behind the bridge */
    bus = qpci_new_pc(s, NULL);
    window = bus->mmio_alloc_ptr >> 16;
    set_up_bridge(bus, QPCI_DEVFN(2, 0), EMPTY_BUS, EMPTY_BUS, 0xfff0, 0);
    set_up_bridge(bus, QPCI_DEVFN(3, 0), CARD_BUS, BRIDGE_BUS,
                  window, window + 0x40);
    set_up_bridge(bus, DEVID(CARD_BUS, BRIDGE_FN), BRIDGE_BUS, BRIDGE_BUS,
                  window + 0x30, window + 0x40);

    ivrs = read_ivrs(s);
    for (i = 0; i <= BRIDGE_FN; i++) {
        g_assert_cmphex(ivrs[DEVID(CARD_BUS, i)], ==,
                        DEVID(CARD_BUS, alias ? 0 : i));
    }
    for (i = 0; i < 256; i++) {
        /* what may be plugged into the empty port later */
        g_assert_cmphex(ivrs[DEVID(EMPTY_BUS, i)], ==,
                        DEVID(EMPTY_BUS, alias && i < 8 ? 0 : i));
        g_assert_cmphex(ivrs[DEVID(BRIDGE_BUS, i)], ==,
                        DEVID(CARD_BUS, alias ? 0 : BRIDGE_FN));
    }

    amdvi_reg_writeq(s, AMDVI_MMIO_DEVICE_TABLE,
                     DEVTAB_ADDR | (DEVTAB_PAGES - 1));
    amdvi_reg_writeq(s, AMDVI_MMIO_COMMAND_BASE,
                     CMDBUF_ADDR | ((uint64_t)CMDBUF_LEN_FIELD << 56));
    amdvi_reg_writeq(s, AMDVI_MMIO_CONTROL,
                     AMDVI_MMIO_CONTROL_AMDVIEN | AMDVI_MMIO_CONTROL_CMDBUFLEN);
    for (i = 0; i <= BRIDGE_FN; i++) {
        set_up_function(s, i);
    }

    for (i = 0; i < ARRAY_SIZE(devs); i++) {
        QPCIDevice *dev = qpci_device_find(bus, devs[i].devid);
        int fn = alias ? 0 : devs[i].fn;
        QPCIBar bar;

        g_assert_nonnull(dev);
        qpci_device_enable(dev);
        bar = qpci_iomap(dev, 0, NULL);
        if (devs[i].msi) {
            uint8_t cap = qpci_find_capability(dev, PCI_CAP_ID_MSI, 0);

            qpci_config_writel(dev, cap + PCI_MSI_ADDRESS_LO, MSI_ADDR);
            qpci_config_writew(dev, cap + PCI_MSI_DATA_64, devs[i].fn);
            qpci_config_writew(dev, cap + PCI_MSI_FLAGS, PCI_MSI_FLAGS_ENABLE);
            qpci_io_writel(dev, bar, EDU_RAISE_IRQ, 1);
            g_string_append_printf(irr, "%d ", VECTOR(fn, devs[i].fn));
        } else {
            uint32_t result = qos_iommu_testdev_trigger_dma(dev, bar, DMA_IOVA,
                                                            TARGET_ADDR(fn), 4,
                                                            0);

            g_assert_cmpuint(result, ==, 0);
            /* the next device must not pass on what this one wrote */
            qtest_writel(s, TARGET_ADDR(fn), 0);
        }
        g_free(dev);
    }

    /* the local APIC now has these interrupts, and no other */
    g_string_append(irr, "\r\n");
    lapic = qtest_hmp(s, "info lapic");
    g_assert_nonnull(strstr(lapic, irr->str));

    qpci_free_pc(bus);
    qtest_quit(s);
}

int main(int argc, char **argv)
{
    g_test_init(&argc, &argv, NULL);
    qtest_add_func("/q35/amd-iommu/cmdbuf-head-wrap", test_cmdbuf_head_wrap);
    qtest_add_data_func("/q35/amd-iommu/slot-alias/off", GINT_TO_POINTER(false),
                        test_slot_alias);
    qtest_add_data_func("/q35/amd-iommu/slot-alias/on", GINT_TO_POINTER(true),
                        test_slot_alias);
    return g_test_run();
}
