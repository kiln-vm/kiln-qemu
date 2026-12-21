# kiln-qemu 扩展参数参考

所有扩展参数默认关闭或保持 QEMU 上游默认行为；不传入任何扩展参数时，与原版 QEMU 11.1.4 行为一致。

## 1. SMBIOS 扩展（补丁 0002）

- **`-smbios type=3,chassis-type=<1..255>`**
  - 设置机箱类型代码（SMBIOS Type 3 offset `0x05`）：例如 `3`（Desktop）、`7`（Tower）、`9`（Laptop）、`10`（Notebook）。
- **`-smbios type=17,form_factor=<1..255>,mem_type=<1..255>`**
  - `form_factor`：内存物理形态，`9` = `DIMM`，`13` = `SODIMM`（默认 `9`）。
  - `mem_type`：内存代际，`24` = `DDR3`，`26` = `DDR4`，`34` = `DDR5`（默认 `7` = `RAM`）；显式指定 `mem_type` 时自动填充 `64-bit` 总线位宽与 `Synchronous`（`0x0080`）细节标志。

## 2. ACPI 扩展（补丁 0003）

均挂载在 `-machine q35,...` 上：

- **`x-oem-creator-id=<最多4字节>`**：覆盖所有 QEMU 生成 ACPI 表头的 4 字节 Creator ID（默认 `BXPC`）。
- **`x-fwcfg-acpi=on|off`**：控制是否在 DSDT 中暴露 `QEMU0002`（fw_cfg）节点（默认 `on`）。
- **`x-acpi-waet=on|off`**：控制是否生成 Windows 虚拟化优化表 `WAET`（默认 `on`）。

## 3. PCI / PCIe 桥 / Q35 / HDA 扩展（补丁 0004）

- **机器级默认子厂商（`-machine q35,...`）**：
  - `x-pci-subvendor-id=0xXXXX` / `x-pci-subdevice-id=0xXXXX`：覆盖 Q35 内置 PCI 设备默认的 `0x1AF4:0x1100`；同时自动覆盖尚未显式指定 `x-id-subvendor` 的 Type 1 PCIe 桥默认 `0x1B36` / `0x1AF4` SSVID。
- **任意 PCI 设备级覆写（`-device <driver>,...`）**：
  - `x-id-vendor=0xXXXX`
  - `x-id-device=0xXXXX`
  - `x-id-subvendor=0xXXXX`（Type 0 写入 `0x2C`；Type 1 PCIe 桥写入 `PCI_CAP_ID_SSVID + 4`）
  - `x-id-subdevice=0xXXXX`（Type 0 写入 `0x2E`；Type 1 PCIe 桥写入 `PCI_CAP_ID_SSVID + 6`）
