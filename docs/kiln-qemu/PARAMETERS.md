# kiln-qemu 扩展参数参考

所有扩展参数默认关闭或保持 QEMU 上游默认行为。没有参数、始终生效的改动有三处：0001 的 USB `SET_CONFIGURATION` 修复、0002 的处理器特征、0004 的 HDA 编解码器厂商 ID。

## 1. SMBIOS 扩展（补丁 0002）

- **`-smbios type=3,chassis-type=<1..255>`**
  - 设置机箱类型代码（SMBIOS Type 3 offset `0x05`）：例如 `3`（Desktop）、`7`（Tower）、`9`（Laptop）、`10`（Notebook）。
- **`-smbios type=17,form_factor=<1..255>,mem_type=<1..255>`**
  - `form_factor`：内存物理形态，`9` = `DIMM`，`13` = `SODIMM`（默认 `9`）。
  - `mem_type`：内存代际，`24` = `DDR3`，`26` = `DDR4`，`34` = `DDR5`（默认 `7` = `RAM`）；显式指定 `mem_type` 时自动填充 `64-bit` 总线位宽与 `Synchronous`（`0x0080`）细节标志。

- **处理器特征（无参数，仅 x86）**
  - SMBIOS Type 4 offset `0x26` 按客户机的 CPU 型号和拓扑填写，上游固定为 `0x02`（Unknown）。
  - `0x04` 64 位；`0x08` 每插槽多于一核；`0x10` 每核多于一线程；`0x20` 执行保护（NX）；`0x40` 虚拟化扩展（SVM 或 VMX）。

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

## 4. USB 透传输入观测与控制桥接（补丁 0005，仅 Linux）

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
- **QOM 运行态统计属性（只读/监控）**：
  - `input-control-pending-x`、`input-control-pending-y`、`input-control-last-sequence`、`input-control-received`、`input-control-applied`、`input-control-rejected`、`input-control-expired`、`input-control-synthetic`、`input-control-wake-failures`。
