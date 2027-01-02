<div align="center">

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/kiln-qemu/images/banner-zh-dark.svg">
  <source media="(prefers-color-scheme: light)" srcset="docs/kiln-qemu/images/banner-zh-light.svg">
  <img alt="kiln-qemu — QEMU 11.1.4 加 4 个可审阅的补丁，一类一个" src="docs/kiln-qemu/images/banner-zh-light.svg" width="100%">
</picture>

<p>
  <a href="https://github.com/kiln-vm/kiln-qemu/releases"><img alt="Release" src="https://img.shields.io/github/v/release/kiln-vm/kiln-qemu?style=flat-square&color=1d4ed8"></a>
  <a href="LICENSE"><img alt="License" src="https://img.shields.io/badge/license-GPL--2.0-blue?style=flat-square"></a>
  <img alt="Upstream" src="https://img.shields.io/badge/upstream-QEMU%2011.1.4-555?style=flat-square">
  <img alt="Patches" src="https://img.shields.io/badge/patches-4-1d4ed8?style=flat-square">
  <img alt="Platform" src="https://img.shields.io/badge/platform-Linux%20x86__64%20%C2%B7%20KVM-555?style=flat-square">
</p>

<p><a href="README.md">English</a> · <b>简体中文</b></p>

<p>
  <a href="#概览">概览</a> ·
  <a href="#功能特性">功能特性</a> ·
  <a href="#架构">架构</a> ·
  <a href="#工作原理">工作原理</a> ·
  <a href="#安装">安装</a> ·
  <a href="#参数参考">参数参考</a> ·
  <a href="#生态">生态</a>
</p>

</div>

**kiln-qemu** 是上游 QEMU 11.1.4 加 4 个补丁，一类一个：USB 修复、硬件信息、USB 输入、AMD 虚拟化，以可审阅的
`git format-patch` 文件放在 [`patches/`](patches/)。[Kiln](https://github.com/kiln-vm/kiln) 启动的就是这个 QEMU，
[kiln-hardware-profile](https://github.com/kiln-vm/kiln-hardware-profile) 也按它的参数生成启动项：
SMBIOS 机箱与内存字段、ACPI 表头与可选表开关、PCI ID 覆写、USB 直通修复、直通 USB 设备的输入报告桥接，
以及客户机里的 AMD IOMMU 和 AMD-V。
给 Kiln 编 QEMU 时，不必再维护一堆本地改动，用这一个带标签的源码树和一套补丁即可。

> [!TIP]
> **推荐搭配：完整的 kiln-vm 组件。** 用 [Kiln](https://github.com/kiln-vm/kiln) 管理虚拟机，用 [kiln-qemu](https://github.com/kiln-vm/kiln-qemu) 作为 QEMU、[kiln-ovmf](https://github.com/kiln-vm/kiln-ovmf) 作为 UEFI 固件，加上 [kiln-hardware-profile](https://github.com/kiln-vm/kiln-hardware-profile) 生成一致的 OEM 硬件身份，最后在 Windows 里用 [kiln-vm-check](https://github.com/kiln-vm/kiln-vm-check) 核对。各组件也能单独搭配原版 QEMU 和 OVMF 使用，但只有整套配合，同一份身份才能贯穿 SMBIOS、ACPI、PCI 和固件：kiln-qemu 的 0002 补丁提供 kiln-hardware-profile 写入的 QEMU 参数，kiln-ovmf 把身份写进固件自己生成的表。

## 概览

源码树是上游 QEMU v11.1.4（标签 `upstream-v11.1.4`）打上 4 个补丁，再加上 Kiln 的文档。
0002–0004 新增的每一项都有自己的参数，不设置就和上游一样。没有参数、始终生效的只有 0001，
它修的是上游 USB 部分的两处错误。

| | |
| :--- | :--- |
| 版本 | `v1.2.2`（2026-12-29），二进制显示 `QEMU emulator version 11.1.4 (v1.2.2)` |
| 上游基线 | QEMU `v11.1.4`，标签 `upstream-v11.1.4`（提交 `6d7abfe5d`） |
| 补丁集 | 4 个补丁，相对上游标签改动 24 个文件，+1999 / −35 行 |
| 构建 | 仅 `x86_64-softmmu`，启用 KVM，安装到 `/opt/kiln-qemu` |
| 语言 | C |
| 平台 | Linux x86_64 宿主机；补丁 0003 仅限 Linux |
| 许可证 | GPL-2.0，与上游 QEMU 相同（[LICENSE](LICENSE)） |
| 相关仓库 | [kiln](https://github.com/kiln-vm/kiln) · [kiln-hardware-profile](https://github.com/kiln-vm/kiln-hardware-profile) · [kiln-ovmf](https://github.com/kiln-vm/kiln-ovmf) · [kiln-vm-check](https://github.com/kiln-vm/kiln-vm-check) |

| 补丁 | 类别 | 子系统 | 文件 | 新增内容 | 引入版本 |
| :--- | :--- | :--- | :--- | :--- | :--- |
| [0001](patches/0001-hw-usb-fix-invalid-SET_CONFIGURATION-and-late-isochr.patch) | USB 修复 | USB 直通 | `hw/usb/host-libusb.c` | `SET_CONFIGURATION` 修复（无参数） | v1.0.0，v1.1.1 重做 |
| | | USB 控制器 | `hw/usb/hcd-xhci.c`、`usb-hcd-xhci-test.c` | 迟到的声音包立即发送（无参数） | v1.2.2 |
| [0002](patches/0002-hw-add-options-for-SMBIOS-ACPI-PCI-and-HDA-identity.patch) | 硬件信息 | SMBIOS | `smbios.c`、`smbios.h`、`fw_cfg.c`、`qemu-options.hx` | `chassis-type`、`processor-*`、`error-correction`、`form_factor`、`mem_type` 等 | v1.0.0，v1.1.4 增补 |
| | | ACPI | `aml-build.c`、`acpi-build.c`、`x86.c` | `x-oem-creator-id`、`x-fwcfg-acpi`、`x-acpi-waet` | v1.0.0 |
| | | PCI / HDA | `pci.c`、`x86.c`、`nvme/ctrl.c`、`hda-codec.c` | `x-id-*`、`x-pci-subvendor-id`、`x-pci-subdevice-id` | v1.0.0，v1.1.4 增补 |
| [0003](patches/0003-usb-host-add-input-report-observer-and-input-control.patch) | USB 输入 | USB 直通 | `hw/usb/host-libusb.c` | `input-report-*`、`input-control-*` | v1.1.0，v1.1.2 修复 |
| [0004](patches/0004-x86-amd-add-x-slot-alias-to-amd-iommu-and-x-svm-asid.patch) | AMD 虚拟化 | AMD IOMMU | `amd_iommu.c`、`acpi-build.c`、`qemu-options.hx`、`amd-iommu-test.c` | `x-slot-alias` | v1.2.0 |
| | | x86 CPU | `target/i386/cpu.c`、`test-x86-cpuid-compat.c` | `x-svm-asids` | v1.2.0 |

四个类别各放什么、新内容归到哪里，见 [补丁分类](#补丁分类)。

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/kiln-qemu/images/patch-matrix-zh-dark.svg">
  <source media="(prefers-color-scheme: light)" srcset="docs/kiln-qemu/images/patch-matrix-zh-light.svg">
  <img alt="补丁矩阵：0001 到 0004 各自涉及的子系统与新增参数" src="docs/kiln-qemu/images/patch-matrix-zh-light.svg" width="100%">
</picture>

## 功能特性

### USB 直通 SET_CONFIGURATION 修复 0001

- **不支持的配置返回 STALL。** 客户机发出 `SET_CONFIGURATION`，而非零的 `bConfigurationValue`
  在设备上不存在时，`usb-host` 按 USB 2.0 §9.4.7 回 `STALL`，已占用的接口和进行中的传输都不动。
  上游会先释放接口，之后才发现这个值不合法：只有一个配置的设备照样回成功；有多个配置的设备则丢掉接口，
  要等客户机重新配置它才恢复。这个补丁最初是为了解决 4K/8K 回报率的 USB 鼠标、键盘在 Windows 客户机里枚举失败。
- **每个合法的 SET_CONFIGURATION 都重新配置设备（v1.1.1）。** 合法的值（包括与当前相同的值）会先像
  `SET_INTERFACE` 一样释放旧端点的等时传输，再释放接口、设置配置、重新占用接口，与上游一致。
  v1.0.0–v1.1.0 在值等于 `udev->configuration` 时直接返回成功；这个字段在拔出后没有清零，
  所以设备插回后接口一直没有重新占用，接下来的 `SET_INTERFACE` 报 `LIBUSB_ERROR_NOT_FOUND`，
  USB 麦克风等设备在客户机里用不了。
- **释放时清干净状态。** `usb_host_release_interfaces()` 同时清零 `configuration`、`ninterfaces`
  和 `altsetting[]`，与 `usb_host_claim_interfaces()` 设置的字段成对，
  设备重新打开时旧的备用设置号不会触发 `usb_host_ep_update()` 的断言。
- **主循环不再卡住。** `SET_CONFIGURATION` 不再同步调用 `usb_host_abort_xfers()`：
  释放接口时这些传输已经结束，同步等待最长会让主循环停 250 ms。

这处修复没有参数，对所有 `usb-host` 设备生效。

### USB 声音不再断 2 秒 0001

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/kiln-qemu/images/late-packets-zh-dark.svg">
  <source media="(prefers-color-scheme: light)" srcset="docs/kiln-qemu/images/late-packets-zh-light.svg">
  <img alt="补丁 0001：虚拟机停住 136 毫秒时，USB 声音在上游和修复后各断多久" src="docs/kiln-qemu/images/late-packets-zh-light.svg" width="100%">
</picture>

- **原因。** USB 的声音每毫秒发一个包，Windows 给每个包写上该在哪一毫秒发出。这个编号（帧号）只有 11 位，
  2048 毫秒转一圈。迟到超过 32 毫秒的包，上游会当成下一圈的，再等一圈才发。所以虚拟机或 QEMU 只停住一下，
  耳机和麦克风就一起断 2 秒。编号刚转完一圈时，迟到 1 毫秒也会这样。
- **现在迟到的包立即发送。** USB 控制器的规范（xHCI §4.11.2.5）规定，最多只能提前 895 毫秒排包，
  超出这个范围的编号只可能已经过去。没到时间的包照旧等到时间再发，与上游相同。
- **积压再多也会发完。** 上游限制一次最多连续处理 256 个包。超出的部分在下一个 0.125 毫秒接着处理，
  不用等客户机再通知一次；客户机停用这个端点时一起取消。

停住的那一段仍然没有声音，这处修复只去掉多等的 2 秒。它没有参数，对 `qemu-xhci`、`nec-usb-xhci` 上的所有 USB 设备生效。

### SMBIOS 字段 0002

- **`-smbios type=3,chassis-type=<n>`** 设置 Type 3 表的机箱类型字节（偏移 `0x05`），例如 `3`
  Desktop、`7` Tower、`9` Laptop、`10` Notebook。不设置时保持上游的 `0x01`（Other）。
- **`-smbios type=4,processor-characteristics=auto`** 让 Type 4 表的特征字（偏移 `0x26`）按客户机实际得到的
  CPU 填写（仅 x86）：64 位、多核、多线程、执行保护、虚拟化扩展（SVM 或 VMX），CPU 型号和拓扑里有的才置位。
  8 核、每核 2 线程并带 SVM 时，值为 `0x7C`。不设置时保持上游的 `0x02`（Unknown）。
- **特征也能逐项写。** `processor-64bit`、`processor-multi-core`、`processor-hw-thread`、`processor-nx`、
  `processor-virt`、`processor-power-control`（`on|off`）各管一位，可以单独用，也可以和 `auto` 一起用；
  写了哪项就以哪项为准。
- **`-smbios type=16,error-correction=<n>`** 设置 Type 16 表的内存纠错类型，例如 `3` 无、`5` 单比特 ECC。
  不设置时保持上游的 `6`（多比特 ECC）。
- **`-smbios type=17,form_factor=<n>`** 设置内存物理形态，例如 `9` DIMM、`13` SODIMM。
  不设置时保持 `0x09`（DIMM）。
- **`-smbios type=17,mem_type=<n>`** 设置内存类型，例如 `24` DDR3、`26` DDR4、`34` DDR5。只写它时，
  表中的总位宽与数据位宽填 64 位，类型细节填 `0x0080`（Synchronous）。不设置时与上游相同：类型 `0x07`（RAM），
  类型细节 `0x02`（Other）。
- **`total_width`、`data_width`、`type_detail`**（同样写在 `type=17` 上）单独设置位宽和类型细节，
  例如带 ECC 的内存条写 `total_width=72`。

### ACPI 表头与可选表 0002

这些是 x86 机器的属性，写在 `-machine q35,...` 上。

- **`x-oem-creator-id=<最多 4 字节>`** 替换 QEMU 生成的每张 ACPI 表表头里的 Creator ID。
  不足 4 字节用空格补齐，超过 4 字节报错。默认 `BXPC`。与上游已有的 `x-oem-id`、`x-oem-table-id` 并列。
- **`x-fwcfg-acpi=on|off`**：`off` 时 DSDT（`\_SB.PCI0` 作用域）里不生成 fw_cfg 设备 `QEMU0002`。默认 `on`。
- **`x-acpi-waet=on|off`**：`off` 时不生成 Windows ACPI 模拟设备表 `WAET`。默认 `on`。

### PCI 标识 0002

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/kiln-qemu/images/pci-ids-zh-dark.svg">
  <source media="(prefers-color-scheme: light)" srcset="docs/kiln-qemu/images/pci-ids-zh-light.svg">
  <img alt="补丁 0002：PCI 厂商、设备与子系统 ID 的来源" src="docs/kiln-qemu/images/pci-ids-zh-light.svg" width="100%">
</picture>

- **任意 PCI 设备的 ID。** `x-id-vendor`、`x-id-device`、`x-id-subvendor`、`x-id-subdevice`（16 位，
  默认 `0` 表示不改）是通用的 PCI 设备属性，任何 PCI 类的 `-device` 都能用。它们在设备 realize 时、
  设备模型写完自己的 ID 之后生效。Type 0 设备的子系统 ID 写到 `0x2C` / `0x2E`；Type 1 桥
  （如 `pcie-root-port`）写到 SSVID capability 的 `+4` / `+6`，前提是桥有这个 capability。
- **NVMe。** 在 `nvme` 上，`x-id-vendor` / `x-id-device` 优先于 `use-intel-id`；只写一个时，另一个保持原来的值。
- **整机默认子系统 ID。** `-machine q35,x-pci-subvendor-id=0x…,x-pci-subdevice-id=0x…` 修改 QEMU
  分配给所有“设备模型自己没设子系统 ID”的 PCI 设备的默认值（上游为 `0x1AF4:0x1100`）。
  以这种方式改了子系统厂商后，SSVID capability 里仍是 `0x1B36` 或 `0x1AF4`、且没设 `x-id-subvendor` 的桥也改用整机默认值。
  设为 `0` 则不改。
- **HDA 编解码器的 ID。** `hda-output`、`hda-duplex`、`hda-micro` 也有同名的四个参数，分别改编解码器 ID 和子系统 ID
  的厂商、设备部分。不设置时与上游相同，例如默认 `mixer=on` 的 `hda-duplex` 两个 ID 都是 `0x1af40022`。

### USB 直通输入报告观测与控制桥接 0003

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/kiln-qemu/images/input-bridge-zh-dark.svg">
  <source media="(prefers-color-scheme: light)" srcset="docs/kiln-qemu/images/input-bridge-zh-light.svg">
  <img alt="补丁 0003：输入报告观测与输入控制桥接的数据流" src="docs/kiln-qemu/images/input-bridge-zh-light.svg" width="100%">
</picture>

两部分都是 `usb-host` 的属性，只在 Linux 上编译，不设置套接字路径就不开启。没有路径时不创建任何套接字，
报告原样交给客户机。

- **输入报告观测（`input-report-socket`）。** `usb-host` 在给定路径上监听 `AF_UNIX` `SOCK_STREAM`
  套接字（路径上已有的文件会先删除）。每完成一次中断 IN 传输就发一帧 96 字节：32 字节 `RFI1` 头
  （时间、序号、厂商/产品 ID、总线、地址、端点、长度）加最多 64 字节报告数据。同一时间只服务一个客户端，
  其余排队。发送从不阻塞：没有客户端或套接字写满时丢弃该帧，连接保留，设备移除时把已发送和已丢弃的数量写进日志。
  `input-report-endpoint` 只观测一个 IN 端点（`0x81`–`0x8f`）；`0`（默认）表示全部。
- **输入控制桥接（`input-control-socket`）。** `usb-host` 绑定一个 `AF_UNIX` `SOCK_DGRAM` 套接字，
  读取 32 字节的 `RFC1` v2 指令：相对 X/Y 位移、主键按下或主键抬起，每条带序号、存活时间（1–500 ms）
  和发出时间。待叠加的位移限制在 ±4096 以内，叠加到所配置中断 IN 端点（`input-control-endpoint`，默认
  `0x81`）的下一份报告上，每份报告每个轴最多 `input-control-max-step`，并在字段取值范围处饱和；
  按住的主键在收到抬起指令或存活时间到期前一直 OR 进按键字节，设备静止时也会按时抬起。
- **合成报告。** 有待叠加的位移或按键变化、而设备还没发报告时，桥接会取消正在等待的 IN 传输，
  用最近一份真实报告为模板（X、Y、滚轮清零）叠加后作为应答，直到待叠加的位移用完。
- **报告布局可配置。** 报告长度（1–64）、X/Y 位宽（8、12 或 16 位）、X/Y、滚轮、按键的偏移以及主键掩码都是属性。
  `12` 表示部分高回报率接收器使用的紧凑布局，X 与 Y 共用中间一个字节。布局在设备 realize 时检查；
  不合法时打印警告、桥接保持关闭，设备本身照常工作。
- **计数器。** `input-control-received`、`-applied`、`-rejected`、`-expired`、`-synthetic`、
  `-wake-failures`、`-pending-x`、`-pending-y`、`-last-sequence` 是 QOM 属性，可用 QMP `qom-get` 读取。
- **套接字权限。** 两个套接字都以 `0666` 权限创建，谁能使用取决于它们所在目录的权限。

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/kiln-qemu/images/report-layouts-zh-dark.svg">
  <source media="(prefers-color-scheme: light)" srcset="docs/kiln-qemu/images/report-layouts-zh-light.svg">
  <img alt="补丁 0003：默认 16 位布局与紧凑 12 位布局" src="docs/kiln-qemu/images/report-layouts-zh-light.svg" width="100%">
</picture>

### AMD IOMMU 与显卡直通一起用 0004

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/kiln-qemu/images/slot-alias-zh-dark.svg">
  <source media="(prefers-color-scheme: light)" srcset="docs/kiln-qemu/images/slot-alias-zh-light.svg">
  <img alt="补丁 0004：x-slot-alias 关闭与打开时，一张卡的两个功能如何使用地址空间" src="docs/kiln-qemu/images/slot-alias-zh-light.svg" width="100%">
</picture>

- **解决什么。** 显卡通常是一张卡带两个功能：画面（功能 0）和 HDMI 声音（功能 1），在宿主机上同属一个 IOMMU 组。
  VFIO 规定一个组只能用一个地址空间，上游的 `amd-iommu` 却给每个功能各一个，所以两者一起用时 QEMU 不启动，
  报 `group N used in multiple address spaces`。
- **`-device amd-iommu,...,x-slot-alias=on`** 让 PCIe 端口下面那个插槽的功能 1–7 都使用功能 0 的请求者 ID，
  读写内存和发中断都一样，整张卡共用一个地址空间。
- **客户机知道这件事。** ACPI 的 `IVRS` 表同时把功能 1–7 登记为功能 0 的别名，之后才插入的功能也包括在内，
  客户机按同样的方式处理它们。
- **范围。** 只管直接接在 PCIe 根端口或交换机端口下面的插槽；根总线 `pcie.0` 上的设备不变，传统 PCI 桥后面的设备仍跟随桥的 ID。
  不同插槽的设备在宿主机上同属一个组时，仍然不能一起直通。
- **默认 `off`**，`IVRS` 表和行为与上游相同。直通设备还需要上游的 `dma-remap=on`，而且 `amd-iommu` 要写在它们前面。

### AMD-V 的编号数量 0004

- **`-cpu ...,x-svm-asids=<n>`** 设置客户机在 CPUID `0x8000000A` 的 `EBX` 里读到的 ASID 数量，
  也就是 AMD-V 能给虚拟机编多少个号。上游写死为 `16`，真实处理器各不相同，查法见 [PARAMETERS.md](docs/kiln-qemu/PARAMETERS.md)。
- **只改这个数字。** CPUID 的其他内容不变。CPU 没有 SVM 时没有这一项，写了也不起作用。
- **默认 `16`**，与上游相同；最小 `2`，因为 0 号留给虚拟机监控程序自己，小于 2 时 QEMU 报错、不启动。

## 架构

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/kiln-qemu/images/architecture-zh-dark.svg">
  <source media="(prefers-color-scheme: light)" srcset="docs/kiln-qemu/images/architecture-zh-light.svg">
  <img alt="kiln-qemu 架构：上游标签、一类一个的 4 个补丁、一个二进制及其使用方" src="docs/kiln-qemu/images/architecture-zh-light.svg" width="100%">
</picture>

- **源码。** `upstream-v11.1.4` 是导入 QEMU 11.1.4 的单个提交。`patches/` 里每个补丁是其上的一类改动；
  把 4 个补丁 `git am` 到该标签上，得到的代码与 `main` 分支相同（见 [开发](#开发)）。
- **补丁。** 一类一个：0001 USB 修复和 0003 USB 输入都改 USB 直通（`hw/usb/host-libusb.c`），0001 还改 USB 控制器
  （`hw/usb/hcd-xhci.c`）；0002 改硬件信息：SMBIOS、ACPI、PCI 标识（`pci.c`、x86 机器、NVMe 与 HDA 编解码器）；0004 改 AMD 虚拟化：模拟的 IOMMU 和 CPU。
- **构建。** 一个 `x86_64-softmmu`、启用 KVM 的 `qemu-system-x86_64`，装在 `/opt/kiln-qemu/bin/`，
  `share/qemu` 指向发行版的 `/usr/share/qemu`。
- **使用方。** Kiln 启动 `[qemu] binary` 指定的程序（先看虚拟机自己的，再看 `host.toml`，最后是 `kilnd --qemu`）。
  kiln-hardware-profile 在 `engine = "kiln-qemu"` 时把 0002 的参数写进启动计划，打开它的 `virtualization`
  时再加上 0004 的；`engine = "stock"` 时只写上游参数。0003 的套接字留给你自己的本地程序，Kiln 各仓库都不使用。

## 工作原理

### usb-host 处理 SET_CONFIGURATION 0001

```mermaid
flowchart LR
    A["客户机发出<br/>SET_CONFIGURATION(n)"] --> B{"n != 0 且没有<br/>配置描述符 n？"}
    B -- "是" --> S["STALL<br/>接口保持不动"]
    B -- "否" --> C["释放等时传输"]
    C --> D["释放接口<br/>清零 configuration、altsetting"]
    D --> E["libusb_set_configuration<br/>（多于一个配置时）"]
    E --> F["重新占用接口"]
    F --> G["usb_host_ep_update"]
```

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/kiln-qemu/images/usb-replug-zh-dark.svg">
  <source media="(prefers-color-scheme: light)" srcset="docs/kiln-qemu/images/usb-replug-zh-light.svg">
  <img alt="补丁 0001：v1.1.1 前后 USB 设备拔插的处理过程" src="docs/kiln-qemu/images/usb-replug-zh-light.svg" width="100%">
</picture>

### USB 控制器何时发送一个声音包 0001

```mermaid
flowchart LR
    A["声音包<br/>带帧号"] --> B{"帧号在未来<br/>895 ms 以内？"}
    B -- "是" --> W["等到那一毫秒再发"]
    B -- "否，已经迟到" --> L["立即发送"]
    L --> N{"已连续处理<br/>256 个包？"}
    N -- "否" --> A
    N -- "是" --> T["0.125 ms 后接着处理"]
    T --> A
```

### 输入桥接如何处理一条控制指令 0003

```mermaid
flowchart LR
    A["RFC1 数据报"] --> B{"长度、魔数、版本、<br/>序号、存活时间、标志、<br/>发出时间合法？"}
    B -- "否" --> R["rejected++"]
    B -- "是" --> C{"发出时间 + 存活时间<br/>已经过去？"}
    C -- "是" --> X["expired++"]
    C -- "否" --> P["待叠加的 X/Y<br/>或主键状态"]
    P --> D{"真实报告<br/>及时到来？"}
    D -- "是" --> M["叠加进该报告<br/>applied++"]
    D -- "否" --> K["取消 IN 传输，<br/>发合成报告<br/>synthetic++"]
    P -- "存活时间先到期" --> X
```

## 运行效果

以下输出来自 v1.2.2 二进制与 `kiln` 命令行，没有启动任何客户机。

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/kiln-qemu/images/term-version-dark.svg">
  <source media="(prefers-color-scheme: light)" srcset="docs/kiln-qemu/images/term-version-light.svg">
  <img alt="终端：qemu-system-x86_64 --version 与 kiln host qemu 的输出" src="docs/kiln-qemu/images/term-version-light.svg">
</picture>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/kiln-qemu/images/term-properties-dark.svg">
  <source media="(prefers-color-scheme: light)" srcset="docs/kiln-qemu/images/term-properties-light.svg">
  <img alt="终端：-machine q35,help 与 -device pcie-root-port,help 中补丁新增的属性" src="docs/kiln-qemu/images/term-properties-light.svg">
</picture>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/kiln-qemu/images/term-usb-host-dark.svg">
  <source media="(prefers-color-scheme: light)" srcset="docs/kiln-qemu/images/term-usb-host-light.svg">
  <img alt="终端：-device usb-host,help 中补丁 0003 新增的 input-* 属性" src="docs/kiln-qemu/images/term-usb-host-light.svg">
</picture>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/kiln-qemu/images/term-virtualization-dark.svg">
  <source media="(prefers-color-scheme: light)" srcset="docs/kiln-qemu/images/term-virtualization-light.svg">
  <img alt="终端：-device amd-iommu,help 与 -device host-x86_64-cpu,help 中补丁 0004 新增的属性" src="docs/kiln-qemu/images/term-virtualization-light.svg">
</picture>

## 环境要求

| 项目 | 用途 | 说明 |
| :--- | :--- | :--- |
| 带 KVM（`/dev/kvm`）的 Linux x86_64 宿主机 | 运行 | 构建只启用 `x86_64-softmmu` 与 KVM |
| `/usr/share/qemu`（Arch 的 `qemu-common`，Debian/Ubuntu 的 `qemu-system-data`） | 运行 | 键位表与 ROM；`/opt/kiln-qemu/share/qemu` 软链到这里 |
| glib2、pixman、libslirp、libusb、libseccomp、libaio、liburing、libcap-ng、gnutls、zstd、numactl | 运行与构建 | 已启用功能所需的共享库 |
| meson、ninja、Python 3、C 工具链、pkg-config、git | 构建 | 见 [从源码构建](#从源码构建) |
| [Kiln](https://github.com/kiln-vm/kiln) + [kiln-ovmf](https://github.com/kiln-vm/kiln-ovmf) | 推荐 | Kiln 用 `[qemu] binary` 选用这个 QEMU；kiln-ovmf 是配套固件 |

## 安装

### 预编译发行版

每个发行版附带 `kiln-qemu-<版本>-linux-x86_64.tar.gz`（按下文配置参数编译并 `strip` 的
`qemu-system-x86_64`）、该版本的 `.patch` 文件和 `SHA256SUMS.txt`。

```bash
curl -LO https://github.com/kiln-vm/kiln-qemu/releases/download/v1.2.2/kiln-qemu-v1.2.2-linux-x86_64.tar.gz
curl -LO https://github.com/kiln-vm/kiln-qemu/releases/download/v1.2.2/SHA256SUMS.txt
sha256sum --ignore-missing -c SHA256SUMS.txt
mkdir kiln-qemu-v1.2.2 && tar -xzf kiln-qemu-v1.2.2-linux-x86_64.tar.gz -C kiln-qemu-v1.2.2
sudo install -Dm755 "$(find kiln-qemu-v1.2.2 -type f -name qemu-system-x86_64)" \
  /opt/kiln-qemu/bin/qemu-system-x86_64
sudo mkdir -p /opt/kiln-qemu/share && sudo ln -sfn /usr/share/qemu /opt/kiln-qemu/share/qemu
```

### 从源码构建

构建依赖：

```bash
# Arch / CachyOS
sudo pacman -S --needed base-devel ninja meson python git pkgconf \
  glib2 pixman libslirp libusb libseccomp libaio liburing libcap-ng gnutls zstd numactl qemu-common

# Debian / Ubuntu
sudo apt install -y build-essential ninja-build meson pkg-config python3 python3-venv git \
  libglib2.0-dev libpixman-1-dev libslirp-dev libusb-1.0-0-dev libseccomp-dev \
  libaio-dev liburing-dev libcap-ng-dev libgnutls28-dev libzstd-dev libnuma-dev qemu-system-data
```

配置、编译与安装（发行版二进制用的就是这套配置）：

```bash
git clone https://github.com/kiln-vm/kiln-qemu.git && cd kiln-qemu
git checkout v1.2.2
mkdir -p build && cd build
../configure --prefix=/opt/kiln-qemu --target-list=x86_64-softmmu \
  --enable-kvm --enable-libusb --enable-linux-aio --enable-linux-io-uring \
  --enable-seccomp --enable-cap-ng --enable-gnutls --enable-zstd --enable-tpm \
  --enable-slirp --enable-numa --enable-pie \
  --disable-docs --disable-guest-agent --disable-user --disable-tools \
  --disable-gtk --disable-sdl --enable-vnc --disable-werror

ninja -j"$(nproc)" qemu-system-x86_64
sudo install -Dm755 qemu-system-x86_64 /opt/kiln-qemu/bin/qemu-system-x86_64
sudo mkdir -p /opt/kiln-qemu/share && sudo ln -sfn /usr/share/qemu /opt/kiln-qemu/share/qemu
```

版本字符串取自 `git describe`，所以从 `v1.2.2` 标签构建的二进制显示 `11.1.4 (v1.2.2)`。发行版二进制另外做了 `strip`。

### 只用补丁

要把改动带到别的 QEMU 11.1.4 git 源码树，用 `git am` 打上补丁集（可无冲突打到 `upstream-v11.1.4`，见 [开发](#开发)）：

```bash
git am /path/to/kiln-qemu/patches/*.patch
```

## 快速开始

### 配合 Kiln

在 `/etc/kiln/host.toml` 里指定二进制（虚拟机自己的 `[qemu] binary` 优先于这里）：

```toml
[qemu]
binary = "/opt/kiln-qemu/bin/qemu-system-x86_64"
```

然后确认 Kiln 能用它：

```bash
kiln host qemu
kiln host qemu /opt/kiln-qemu/bin/qemu-system-x86_64
```

kiln-hardware-profile 的 `engine = "kiln-qemu"`（默认值）会生成 0002 的参数；0004 的参数在打开它的
`virtualization` 时才写入。见它的 [README](https://github.com/kiln-vm/kiln-hardware-profile#readme)。

### 直接写在命令行上

这些都是普通的 QEMU 参数，下面的取值只是示例：

```bash
# 0002：机器属性
-machine q35,accel=kvm,x-oem-creator-id=ABCD,x-fwcfg-acpi=off,x-acpi-waet=off,\
x-pci-subvendor-id=0x1234,x-pci-subdevice-id=0x5678

# 0002：SMBIOS 机箱、处理器与内存
-smbios type=3,chassis-type=3
-smbios type=4,processor-characteristics=auto
-smbios type=16,error-correction=3
-smbios type=17,form_factor=13,mem_type=34

# 0002：单设备 ID
-device pcie-root-port,id=rp1,chassis=1,x-id-subvendor=0x1234,x-id-subdevice=0x5678

# 0003：在直通设备上开启观测与控制桥接，使用紧凑 12 位布局
-device usb-host,vendorid=0x1234,productid=0x5678,\
input-report-socket=/run/user/1000/usb-observer.sock,\
input-control-socket=/run/user/1000/usb-control.sock,\
input-control-delta-bits=12,input-control-x-offset=2,input-control-y-offset=3

# 0004：AMD IOMMU，直通一张卡的两个功能；amd-iommu 写在最前面
-device amd-iommu,dma-remap=on,x-slot-alias=on
-device pcie-root-port,id=rp2,chassis=2
-device vfio-pci,host=0000:01:00.0,bus=rp2,addr=0x0.0,multifunction=on
-device vfio-pci,host=0000:01:00.1,bus=rp2,addr=0x0.1

# 0004：AMD-V 的编号数量
-cpu host,x-svm-asids=32768
```

用 `-machine q35,help`、`-device <名称>,help` 查看二进制支持的属性（见 [运行效果](#运行效果)）。

## 参数参考

完整参数说明见 [docs/kiln-qemu/PARAMETERS.md](docs/kiln-qemu/PARAMETERS.md)。

### SMBIOS 0002

| 参数 | 取值 | 不设置时 |
| :--- | :--- | :--- |
| `-smbios type=3,chassis-type=` | SMBIOS 机箱类型，如 `3`、`7`、`9`、`10` | `0x01` Other |
| `-smbios type=4,processor-characteristics=` | `auto`：按客户机 CPU 填写 | `0x02` Unknown |
| `-smbios type=4,processor-64bit=` | `on` / `off`，位 `0x04` | 跟随上一项 |
| `-smbios type=4,processor-multi-core=` | `on` / `off`，位 `0x08` | 跟随上一项 |
| `-smbios type=4,processor-hw-thread=` | `on` / `off`，位 `0x10` | 跟随上一项 |
| `-smbios type=4,processor-nx=` | `on` / `off`，位 `0x20` | 跟随上一项 |
| `-smbios type=4,processor-virt=` | `on` / `off`，位 `0x40` | 跟随上一项 |
| `-smbios type=4,processor-power-control=` | `on` / `off`，位 `0x80` | 不置位 |
| `-smbios type=16,error-correction=` | `1`–`7`，如 `3` 无、`5` 单比特 ECC | `0x06` 多比特 ECC |
| `-smbios type=17,form_factor=` | 如 `9` DIMM、`13` SODIMM | `0x09` DIMM |
| `-smbios type=17,mem_type=` | 如 `24` DDR3、`26` DDR4、`34` DDR5 | `0x07` RAM |
| `-smbios type=17,total_width=`、`data_width=` | 位宽，单位是位 | 未知；写了 `mem_type` 时 `64` |
| `-smbios type=17,type_detail=` | 类型细节标志，如 `0x80` Synchronous | `0x02` Other；写了 `mem_type` 时 `0x80` |

### 机器属性 0002

| 属性 | 类型 | 默认 | 作用 |
| :--- | :--- | :--- | :--- |
| `x-oem-creator-id` | 字符串，≤ 4 字节 | `BXPC` | 每张 ACPI 表表头的 Creator ID |
| `x-fwcfg-acpi` | bool | `on` | `off` 时 DSDT 不含 `QEMU0002` |
| `x-acpi-waet` | bool | `on` | `off` 时不生成 `WAET` |
| `x-pci-subvendor-id` | uint16 | `0x1AF4` | 默认子系统厂商 ID；`0` 不改 |
| `x-pci-subdevice-id` | uint16 | `0x1100` | 默认子系统 ID；`0` 不改 |

### PCI 设备属性 0002

| 属性 | 类型 | 默认 | 写入位置 |
| :--- | :--- | :--- | :--- |
| `x-id-vendor` | uint16 | `0`（不改） | 厂商 ID `0x00` |
| `x-id-device` | uint16 | `0`（不改） | 设备 ID `0x02` |
| `x-id-subvendor` | uint16 | `0`（不改） | `0x2C`（Type 0）或 SSVID `+4`（Type 1） |
| `x-id-subdevice` | uint16 | `0`（不改） | `0x2E`（Type 0）或 SSVID `+6`（Type 1） |

`hda-output`、`hda-duplex`、`hda-micro` 有同名的四个参数，写入编解码器 ID 与子系统 ID 的高、低 16 位。

### usb-host 属性 0003 仅 Linux

| 属性 | 类型 | 默认 | 含义 |
| :--- | :--- | :--- | :--- |
| `input-report-socket` | 路径 | 不设置（关闭） | `SOCK_STREAM` 观测套接字 |
| `input-report-endpoint` | uint8 | `0`（全部） | 只发送该 IN 端点的帧（`0x81`–`0x8f`） |
| `input-control-socket` | 路径 | 不设置（关闭） | `SOCK_DGRAM` 控制套接字 |
| `input-control-endpoint` | uint8 | `0x81`（129） | 被修改报告的 IN 端点（`0x81`–`0x8f`） |
| `input-control-report-length` | uint8 | `8` | 报告字节数，1–64 |
| `input-control-delta-bits` | uint8 | `16` | `8`、`16`（小端）或 `12`（紧凑） |
| `input-control-x-offset` | uint8 | `2` | X 的字节偏移 |
| `input-control-y-offset` | uint8 | `4` | Y 的字节偏移；紧凑布局下必须是 X + 1 |
| `input-control-wheel-offset` | uint8 | `1` | 滚轮字节，合成报告中清零；`255` 表示没有 |
| `input-control-buttons-offset` | uint8 | `0` | 按键字节 |
| `input-control-primary-mask` | uint8 | `1` | 主键所在位，不能为 0 |
| `input-control-max-step` | uint16 | `32` | 每份报告每个轴最多叠加的位移，1–1024 |

启动后只读，用 `qom-get` 读取，启动参数里不要写：`input-control-pending-x`、`-pending-y`、`-last-sequence`、
`-received`、`-applied`、`-rejected`、`-expired`、`-synthetic`、`-wake-failures`。

### AMD 虚拟化 0004

| 参数 | 类型 | 默认 | 作用 |
| :--- | :--- | :--- | :--- |
| `-device amd-iommu,x-slot-alias=` | bool | `off` | `on` 时 PCIe 端口下同一插槽的功能 1–7 使用功能 0 的请求者 ID，并写进 `IVRS` 表 |
| `-cpu …,x-svm-asids=` | uint32，≥ 2 | `16` | CPUID `0x8000000A` 的 `EBX`，ASID 数量；CPU 带 SVM 时才有 |

### 帧格式 0003

观测帧（96 字节 `RFI1`）与控制指令（32 字节 `RFC1` v2）的逐字节格式、连接规则和示例程序，见
[docs/kiln-qemu/INPUT-SOCKETS.md](docs/kiln-qemu/INPUT-SOCKETS.md)。

## 生态

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/kiln-qemu/images/ecosystem-zh-dark.svg">
  <source media="(prefers-color-scheme: light)" srcset="docs/kiln-qemu/images/ecosystem-zh-light.svg">
  <img alt="Kiln 生态" src="docs/kiln-qemu/images/ecosystem-zh-light.svg" width="100%">
</picture>

| 仓库 | 角色 | 最新版本 | 语言 |
| :--- | :--- | :--- | :--- |
| [kiln](https://github.com/kiln-vm/kiln) | 编排器：`kilnd` 守护进程 + `kiln` 命令行 | v0.11.1 | Rust |
| [kiln-qemu](https://github.com/kiln-vm/kiln-qemu) | QEMU 11.1.4 + 按类别划分的补丁 | v1.2.2 | C |
| [kiln-ovmf](https://github.com/kiln-vm/kiln-ovmf) | 动态 OEM UEFI 固件（edk2-stable202611） | v1.1.1 | EDK II / Python |
| [kiln-hardware-profile](https://github.com/kiln-vm/kiln-hardware-profile) | Plan v2 插件：一致的 OEM 硬件身份 | v1.5.0 | Python |
| [kiln-vm-check](https://github.com/kiln-vm/kiln-vm-check) | Windows 客户机身份与一致性检查工具 | v1.2.0 | Go |

## 文档

- [docs/kiln-qemu/PARAMETERS.md](docs/kiln-qemu/PARAMETERS.md)：所有新增参数。
- [docs/kiln-qemu/INPUT-SOCKETS.md](docs/kiln-qemu/INPUT-SOCKETS.md)：输入观测与控制的对接说明。
- [docs/kiln-qemu/CHANGELOG.md](docs/kiln-qemu/CHANGELOG.md)：各版本的变更。
- [patches/](patches/)：4 个补丁及其提交说明。
- [README.rst](README.rst) 与 [docs/](docs/)：上游 QEMU 自带的文档（英文）。
- [Releases](https://github.com/kiln-vm/kiln-qemu/releases)：各版本的二进制、补丁与校验值。

## 开发

### 补丁分类

| 类别 | 补丁 | 归到这里的内容 | kiln-hardware-profile 里对应的小节 |
| :--- | :--- | :--- | :--- |
| USB 修复 | 0001 | 上游 USB 部分的错误。只有这一类可以没有参数、始终生效 | 无 |
| 硬件信息 | 0002 | 客户机读到的型号、编号和固件表：SMBIOS、ACPI、PCI / HDA | `smbios`、`acpi`、`pci`、`disks` |
| USB 输入 | 0003 | 直通 USB 设备的输入报告 | 无 |
| AMD 虚拟化 | 0004 | 客户机自己运行虚拟机时用到的 AMD 功能：IOMMU、CPU | `virtualization` |

v1.2.0 及以前分成 7 个补丁，新旧编号对照见 [更新日志](docs/kiln-qemu/CHANGELOG.md)。

加新内容时：

1. 一个类别一个补丁：先看属于哪一类，并进那一类的补丁。四类都不合适，才新增一个类别和补丁，编号往后排，已有的编号不变。
2. 除了 USB 修复，每一项都要有自己的参数，不写时和上游完全一样。
3. 能自动检查的带上测试，放在 `tests/qtest/`，0001 和 0004 就是这样。
4. 写进 [PARAMETERS.md](docs/kiln-qemu/PARAMETERS.md) 里对应的一节和更新日志；要由插件填值的，在插件对应的小节加开关，默认关闭。

四个补丁互不依赖，每个都能单独打到上游标签上。

### 维护补丁集

补丁集按“每个类别一个提交”维护在上游标签之上，后续改动并入它所属的那个补丁。每次改动在 `main` 上仍是单独的提交：

- 0001：`fbcc2ece6`、`e4aeac842`、`87ab5a669`
- 0002：SMBIOS 的 `65fe9aebd`、`ce520b147`、`cdbf5f33e`，ACPI 的 `29bae7377`，PCI / HDA 的 `fb0e93718`、`6aa0428f3`
- 0003：`d5a8ab524`、`7908fdaa6`、`81ca850a2`、`2ecb152af`
- 0004：IOMMU 的 `090bd633c`，CPU 的 `c90a1af44`

`9383ea27b` 只整理代码格式，分别并进 0002 和 0003。

```mermaid
flowchart LR
    A["导入新上游<br/>标签 upstream-vX"] --> B["git am patches/*.patch<br/>解决冲突"]
    B --> C["构建与测试<br/>configure + ninja"]
    C --> D["按类别合并改动<br/>git format-patch"]
    D --> E["git am 到干净标签<br/>与 main 对比"]
    E --> F["打标签，发布二进制、<br/>补丁与 SHA256SUMS"]
```

上游的 `.gitignore` 忽略 `*.patch`，新的补丁文件要用 `git add -f patches/` 添加。

确认导出的补丁集能还原 `main` 的源码（在仓库根目录执行）：

```bash
git worktree add -b series-check ../series-check upstream-v11.1.4
cd ../series-check
git am ../kiln-qemu/patches/*.patch
git diff --shortstat upstream-v11.1.4
git diff --quiet main -- . ':!patches' ':!docs/kiln-qemu' ':!README*' && echo identical
```

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/kiln-qemu/images/term-series-check-dark.svg">
  <source media="(prefers-color-scheme: light)" srcset="docs/kiln-qemu/images/term-series-check-light.svg">
  <img alt="终端：把补丁 0001 到 0004 git am 到 upstream-v11.1.4 后与 main 源码一致" src="docs/kiln-qemu/images/term-series-check-light.svg">
</picture>

## 目录结构

只列出与上游 QEMU 不同的部分：

```text
kiln-qemu/
├── patches/                     # 0001–0004，基于 upstream-v11.1.4 的 git format-patch
├── docs/kiln-qemu/
│   ├── PARAMETERS.md            # 参数参考
│   ├── INPUT-SOCKETS.md         # 输入观测与控制的对接说明
│   ├── CHANGELOG.md             # 版本变更
│   └── images/                  # README 配图（浅色/深色 SVG）
├── hw/usb/host-libusb.c         # 0001、0003
├── hw/usb/hcd-xhci.c            # 0001
├── hw/smbios/smbios.c           # 0002
├── hw/acpi/aml-build.c          # 0002
├── hw/i386/acpi-build.c         # 0002、0004
├── hw/i386/amd_iommu.c          # 0004
├── hw/i386/fw_cfg.c             # 0002
├── hw/i386/x86.c                # 0002
├── hw/pci/pci.c                 # 0002
├── hw/nvme/ctrl.c               # 0002
├── hw/audio/hda-codec.c         # 0002
├── target/i386/cpu.c            # 0004
├── tests/qtest/                 # 0001 的测试：usb-hcd-xhci-test.c；0004 的测试：amd-iommu-test.c、test-x86-cpuid-compat.c
├── include/hw/…                 # 0002 的头文件
├── qemu-options.hx              # 0002、0004
├── README.md                    # 英文说明
└── README.zh-CN.md              # 本文件
```

## 许可证

QEMU 整体以 GNU 通用公共许可证第 2 版（GPL-2.0）发布，各文件可带有与之兼容的单独许可。详见
[LICENSE](LICENSE)、[COPYING](COPYING) 与 [COPYING.LIB](COPYING.LIB)。补丁按相同条款分发。
