# kiln-qemu 扩展参数参考

不传入任何扩展参数时，与原版 QEMU 11.1.4 行为一致。唯一没有参数、始终生效的是补丁 0001，它修正上游 USB 部分的两处错误：`SET_CONFIGURATION` 的处理，以及迟到的声音包要多等 2 秒。

## 1. SMBIOS 扩展（补丁 0002）

- **`-smbios type=3,chassis-type=<1..255>`**
  - 设置机箱类型代码（SMBIOS Type 3 offset `0x05`）：例如 `3`（Desktop）、`7`（Tower）、`9`（Laptop）、`10`（Notebook）。
  - 默认 `1`（Other）。
- **`-smbios type=4,...`**：处理器特征（SMBIOS Type 4 offset `0x26`），默认 `0x02`（Unknown）
  - `processor-characteristics=auto`：按客户机的 CPU 型号和拓扑填写，有的才置位（仅 x86）。
  - 下面各项单独设置一位，可以单独用，也可以和 `auto` 一起用；写了的项以写的为准，与先后顺序无关。

    | 参数（`on\|off`） | 位 | 含义 | `auto` 时何时置位 |
    | :--- | :--- | :--- | :--- |
    | `processor-64bit` | `0x04` | 64 位 | CPU 有长模式 |
    | `processor-multi-core` | `0x08` | 多核 | 每插槽多于一核 |
    | `processor-hw-thread` | `0x10` | 硬件线程 | 每核多于一线程 |
    | `processor-nx` | `0x20` | 执行保护 | CPU 有 NX |
    | `processor-virt` | `0x40` | 虚拟化扩展 | CPU 有 SVM 或 VMX |
    | `processor-power-control` | `0x80` | 功耗与性能控制 | 不置位，需要时自己写 `on` |

- **`-smbios type=16,error-correction=<1..7>`**
  - 内存纠错类型（SMBIOS Type 16 offset `0x06`）：`3` = 无，`4` = 奇偶校验，`5` = 单比特 ECC，`6` = 多比特 ECC，`7` = CRC（默认 `6`）。
- **`-smbios type=17,...`**
  - `form_factor=<1..255>`：内存物理形态，`9` = `DIMM`，`13` = `SODIMM`（默认 `9`）。
  - `mem_type=<1..255>`：内存代际，`24` = `DDR3`，`26` = `DDR4`，`34` = `DDR5`（默认 `7` = `RAM`）。
  - `total_width=<1..65535>` / `data_width=<1..65535>`：总位宽与数据位宽，单位是位；带 ECC 的内存条总位宽是 `72`。默认未知（`0xFFFF`），写了 `mem_type` 时默认 `64`。
  - `type_detail=<1..65535>`：类型细节标志，例如 `0x80` = `Synchronous`。默认 `0x02`（Other），写了 `mem_type` 时默认 `0x80`。

数值超出范围时 QEMU 报错，不会启动。同一个 `type` 写多次时，后写的项覆盖先写的同名项。

## 2. ACPI 扩展（补丁 0002）

均挂载在 `-machine q35,...` 上：

- **`x-oem-creator-id=<最多4字节>`**：覆盖所有 QEMU 生成 ACPI 表头的 4 字节 Creator ID（默认 `BXPC`）。
- **`x-fwcfg-acpi=on|off`**：控制是否在 DSDT 中暴露 `QEMU0002`（fw_cfg）节点（默认 `on`）。
- **`x-acpi-waet=on|off`**：控制是否生成 Windows 虚拟化优化表 `WAET`（默认 `on`）。

## 3. PCI / PCIe 桥 / Q35 / HDA 扩展（补丁 0002）

- **机器级默认子厂商（`-machine q35,...`）**：
  - `x-pci-subvendor-id=0xXXXX` / `x-pci-subdevice-id=0xXXXX`：覆盖 Q35 内置 PCI 设备默认的 `0x1AF4:0x1100`；同时自动覆盖尚未显式指定 `x-id-subvendor` 的 Type 1 PCIe 桥默认 `0x1B36` / `0x1AF4` SSVID。
- **任意 PCI 设备级覆写（`-device <driver>,...`）**：
  - `x-id-vendor=0xXXXX`
  - `x-id-device=0xXXXX`
  - `x-id-subvendor=0xXXXX`（Type 0 写入 `0x2C`；Type 1 PCIe 桥写入 `PCI_CAP_ID_SSVID + 4`）
  - `x-id-subdevice=0xXXXX`（Type 0 写入 `0x2E`；Type 1 PCIe 桥写入 `PCI_CAP_ID_SSVID + 6`）
  - 默认 `0`，表示保持设备原来的值；四项互不影响，可以只写其中一项。
- **模拟 HDA 编解码器（`-device hda-output|hda-duplex|hda-micro,...`）**：同名的四个参数，改的是编解码器自己的 ID，默认 `0` 同样表示不改。
  - `x-id-vendor` / `x-id-device`：编解码器 ID（参数 `0x00`）的高 16 位 / 低 16 位。
  - `x-id-subvendor` / `x-id-subdevice`：子系统 ID（参数 `0x01` 与 `GET_SUBSYSTEM_ID`）的高 16 位 / 低 16 位。
  - 不写时与上游相同，例如默认 `mixer=on` 的 `hda-duplex` 两个 ID 都是 `0x1af40022`。

## 4. USB 透传输入观测与控制桥接（补丁 0003，仅 Linux）

均挂载在 `-device usb-host,...` 上，未设置套接字路径时默认完全关闭。帧格式、连接规则和示例见 [INPUT-SOCKETS.md](INPUT-SOCKETS.md)。

- **输入报告观测（`AF_UNIX SOCK_STREAM` 服务端）**：
  - `input-report-socket=<path>`：监听并向连接的观测客户端推送 96 字节二进制输入报告帧（32 字节 `RFI1` 头 + 64 字节报告数据）。
  - `input-report-endpoint=<0|0x81..0x8f>`：过滤观测的 USB IN 端点，`0` 表示全部端点（默认 `0`）。
- **输入控制桥接（`AF_UNIX SOCK_DGRAM`）**：
  - `input-control-socket=<path>`：接收 32 字节 `RFC1` v2 控制指令并叠加/合成鼠标位移与主按键事件。
  - `input-control-endpoint=<0x81..0x8f>`：目标 USB IN 端点（默认 `0x81`）。
  - `input-control-report-length=<1..64>`：HID 输入报告字节长度（默认 `8`）。
  - `input-control-delta-bits=<8|12|16>`：X/Y 相对位移位宽；`12` 表示紧凑 12-bit 有符号共享中间字节布局（默认 `16`）。
  - `input-control-x-offset` / `input-control-y-offset`：X/Y 位移在报告中的字节偏移（默认 `2` / `4`；`12-bit` 紧凑布局下要求 `y = x + 1`）。
  - `input-control-wheel-offset`：滚轮字节偏移，`255` 表示禁用（默认 `1`）。
  - `input-control-buttons-offset` / `input-control-primary-mask`：按键字节偏移与主按键位掩码（默认 `0` / `1`）。
  - `input-control-max-step=<1..1024>`：单次报告最大叠加步长（默认 `32`）。
- **QOM 运行态统计属性**：启动后只读，用 QMP `qom-get` 读取；启动参数里不要写。各项含义见 [INPUT-SOCKETS.md 第 6 节](INPUT-SOCKETS.md#6-排查)。
  - `input-control-pending-x`、`input-control-pending-y`、`input-control-last-sequence`、`input-control-received`、`input-control-applied`、`input-control-rejected`、`input-control-expired`、`input-control-synthetic`、`input-control-wake-failures`。

## 5. AMD 虚拟化（补丁 0004）

- **`-device amd-iommu,...,x-slot-alias=on|off`**（默认 `off`）
  - `on` 时，直接接在 PCIe 根端口或交换机端口下面的插槽里，功能 1–7 都使用功能 0 的请求者 ID，读写内存和发中断都一样；`IVRS` 表把它们登记为功能 0 的别名，之后插入的功能也包括在内。
  - 用途：一张卡的几个功能在宿主机上同属一个 IOMMU 组时（例如显卡的画面和声音），可以和 `amd-iommu` 一起直通。`off` 时 QEMU 报 `group N used in multiple address spaces`，不启动。
  - 不改变根总线 `pcie.0` 上的设备；传统 PCI 桥后面的设备仍跟随桥的 ID。不同插槽的设备在宿主机上同属一个组时，仍然不能一起直通。
  - 配套要求（都是上游的规定）：直通设备需要 `dma-remap=on`；`amd-iommu` 必须写在直通设备前面。
  - 用 KVM 时，上游默认不开中断重映射（`amd-iommu` 的 `intremap`），客户机只能用它转换内存地址；需要时加上 `-machine kernel-irqchip=split`。
- **`-cpu ...,x-svm-asids=<2..4294967295>`**（默认 `16`）
  - 设置 CPUID `0x8000000A` 的 `EBX`：AMD-V 的 ASID 数量。CPU 带 SVM 时才有这一项。小于 `2` 时报错，因为 0 号留给虚拟机监控程序自己。
  - 宿主机处理器自己的数量可以这样查（需要 C 编译器）：

    ```bash
    printf '#include <cpuid.h>\n#include <stdio.h>\nint main(void) { unsigned a, b, c, d; __cpuid(0x8000000a, a, b, c, d); printf("%%u\\n", b); }\n' > asids.c && cc asids.c -o asids && ./asids
    ```
