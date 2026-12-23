<div align="center">

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/kiln-qemu/images/banner-zh-dark.svg">
  <source media="(prefers-color-scheme: light)" srcset="docs/kiln-qemu/images/banner-zh-light.svg">
  <img alt="kiln-qemu — QEMU 11.1.4 加 5 个可审阅的子系统补丁" src="docs/kiln-qemu/images/banner-zh-light.svg" width="100%">
</picture>

<p>
  <a href="https://github.com/kiln-vm/kiln-qemu/releases"><img alt="Release" src="https://img.shields.io/github/v/release/kiln-vm/kiln-qemu?style=flat-square&color=1d4ed8"></a>
  <a href="LICENSE"><img alt="License" src="https://img.shields.io/badge/license-GPL--2.0-blue?style=flat-square"></a>
  <img alt="Upstream" src="https://img.shields.io/badge/upstream-QEMU%2011.1.4-555?style=flat-square">
  <img alt="Patches" src="https://img.shields.io/badge/patches-5-1d4ed8?style=flat-square">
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

**kiln-qemu** 是上游 QEMU 11.1.4 加 5 个小补丁，每个子系统一个，以可审阅的 `git format-patch`
文件放在 [`patches/`](patches/)。[Kiln](https://github.com/kiln-vm/kiln) 启动的就是这个 QEMU，
[kiln-hardware-profile](https://github.com/kiln-vm/kiln-hardware-profile) 也按它的参数生成启动项：
SMBIOS 机箱与内存字段、ACPI 表头与可选表开关、PCI ID 覆写、USB 直通修复，以及直通 USB 设备的输入报告桥接。
给 Kiln 编 QEMU 时，不必再维护一堆本地改动，用这一个带标签的源码树和一套补丁即可。

> [!TIP]
> **推荐搭配：完整的 kiln-vm 组件。** 用 [Kiln](https://github.com/kiln-vm/kiln) 管理虚拟机，用 [kiln-qemu](https://github.com/kiln-vm/kiln-qemu) 作为 QEMU、[kiln-ovmf](https://github.com/kiln-vm/kiln-ovmf) 作为 UEFI 固件，加上 [kiln-hardware-profile](https://github.com/kiln-vm/kiln-hardware-profile) 生成一致的 OEM 硬件身份，最后在 Windows 里用 [kiln-vm-check](https://github.com/kiln-vm/kiln-vm-check) 核对。各组件也能单独搭配原版 QEMU 和 OVMF 使用，但只有整套配合，同一份身份才能贯穿 SMBIOS、ACPI、PCI 和固件：kiln-qemu 的 0002–0004 补丁提供 kiln-hardware-profile 写入的 QEMU 参数，kiln-ovmf 把身份写进固件自己生成的表。

## 概览

源码树是上游 QEMU v11.1.4（标签 `upstream-v11.1.4`）打上 5 个补丁，再加上 Kiln 的文档。
0002–0005 新增的参数不设置就不起作用。有两处改动始终生效：0001 的 USB `SET_CONFIGURATION` 修复，
以及 0004 设定的 HDA 编解码器厂商 ID（见 [PCI 标识](#pci-标识-0004)）。

| | |
| :--- | :--- |
| 版本 | `v1.1.1`（2026-12-23），二进制显示 `QEMU emulator version 11.1.4 (v1.1.1)` |
| 上游基线 | QEMU `v11.1.4`，标签 `upstream-v11.1.4`（提交 `6d7abfe5d`） |
| 补丁集 | 5 个补丁，相对上游标签改动 12 个文件，+1132 / −15 行 |
| 构建 | 仅 `x86_64-softmmu`，启用 KVM，安装到 `/opt/kiln-qemu` |
| 语言 | C |
| 平台 | Linux x86_64 宿主机；补丁 0005 仅限 Linux |
| 许可证 | GPL-2.0，与上游 QEMU 相同（[LICENSE](LICENSE)） |
| 相关仓库 | [kiln](https://github.com/kiln-vm/kiln) · [kiln-hardware-profile](https://github.com/kiln-vm/kiln-hardware-profile) · [kiln-ovmf](https://github.com/kiln-vm/kiln-ovmf) · [kiln-vm-check](https://github.com/kiln-vm/kiln-vm-check) |

| 补丁 | 子系统 | 文件 | 新增内容 | 引入版本 |
| :--- | :--- | :--- | :--- | :--- |
| [0001](patches/0001-usb-host-return-STALL-on-invalid-SET_CONFIGURATION-p.patch) | USB 直通 | `hw/usb/host-libusb.c` | `SET_CONFIGURATION` 修复（无参数） | v1.0.0，v1.1.1 重做 |
| [0002](patches/0002-smbios-add-chassis-type-type-3-and-form_factor-mem_t.patch) | SMBIOS | `hw/smbios/smbios.c` | `chassis-type`、`form_factor`、`mem_type` | v1.0.0 |
| [0003](patches/0003-acpi-x86-add-x-oem-creator-id-x-fwcfg-acpi-and-x-acp.patch) | ACPI | `aml-build.c`、`acpi-build.c`、`x86.c` | `x-oem-creator-id`、`x-fwcfg-acpi`、`x-acpi-waet` | v1.0.0 |
| [0004](patches/0004-pci-x86-hda-add-x-id-overrides-bridge-SSVID-support-.patch) | PCI / HDA | `pci.c`、`x86.c`、`nvme/ctrl.c`、`hda-codec.c` | `x-id-*`、`x-pci-subvendor-id`、`x-pci-subdevice-id` | v1.0.0 |
| [0005](patches/0005-usb-host-add-input-report-observer-and-input-control.patch) | USB 直通 | `hw/usb/host-libusb.c` | `input-report-*`、`input-control-*` | v1.1.0 |

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/kiln-qemu/images/patch-matrix-zh-dark.svg">
  <source media="(prefers-color-scheme: light)" srcset="docs/kiln-qemu/images/patch-matrix-zh-light.svg">
  <img alt="补丁矩阵：0001 到 0005 各自涉及的子系统与新增参数" src="docs/kiln-qemu/images/patch-matrix-zh-light.svg" width="100%">
</picture>

## 功能特性

### USB 直通 SET_CONFIGURATION 修复 0001

- **不支持的配置返回 STALL。** 客户机发出 `SET_CONFIGURATION`，而非零的 `bConfigurationValue`
  在设备上不存在时，`usb-host` 按 USB 2.0 §9.4.7 回 `STALL`，已占用的接口和进行中的传输都不动。
  上游会先释放接口，之后才发现这个值不合法。这个补丁最初是为了解决 4K/8K 回报率的 USB 鼠标、键盘在
  Windows 客户机里枚举失败。
- **每个合法的 SET_CONFIGURATION 都重新配置设备（v1.1.1）。** 合法的值（包括与当前相同的值）会先像
  `SET_INTERFACE` 一样释放旧端点的等时传输，再释放接口、设置配置、重新占用接口，与上游一致。
  v1.0.0–v1.1.0 在值等于 `udev->configuration` 时直接返回成功；这个字段在拔出后没有清零，
  所以设备插回后接口一直没有重新占用，接下来的 `SET_INTERFACE` 报 `LIBUSB_ERROR_NOT_FOUND`，
  USB 麦克风等设备在客户机里用不了。
- **释放时清干净状态。** `usb_host_release_interfaces()` 同时清零 `configuration`、`ninterfaces`
  和 `altsetting[]`，与 `usb_host_claim_interfaces()` 设置的字段成对，设备重新打开时旧的备用设置号
  不会触发 `usb_host_ep_update()` 的断言。
- **主循环不再卡住。** `SET_CONFIGURATION` 不再同步调用 `usb_host_abort_xfers()`：释放接口时这些传输
  已经结束，同步等待最长会让主循环停 250 ms。

这个补丁没有参数，对所有 `usb-host` 设备生效。

### SMBIOS 机箱与内存设备 0002

- **`-smbios type=3,chassis-type=<n>`** 设置 Type 3 表的机箱类型字节（偏移 `0x05`），例如 `3`
  Desktop、`7` Tower、`9` Laptop、`10` Notebook。不设置时保持上游的 `0x01`（Other）。
- **`-smbios type=17,form_factor=<n>`** 设置内存物理形态，例如 `9` DIMM、`13` SODIMM。
  不设置或为 `0` 时保持 `0x09`（DIMM）。
- **`-smbios type=17,mem_type=<n>`** 设置内存类型，例如 `24` DDR3、`26` DDR4、`34` DDR5。设置后表中还会写入
  64 位总位宽与数据位宽，类型细节为 `0x0080`（Synchronous）。不设置时与上游相同：类型 `0x07`（RAM），
  类型细节 `0x02`（Other）。

### ACPI 表头与可选表 0003

这些是 x86 机器的属性，写在 `-machine q35,...` 上。

- **`x-oem-creator-id=<最多 4 字节>`** 替换 QEMU 生成的每张 ACPI 表表头里的 Creator ID。
  不足 4 字节用空格补齐，超过 4 字节报错。默认 `BXPC`。与上游已有的 `x-oem-id`、`x-oem-table-id` 并列。
- **`x-fwcfg-acpi=on|off`**：`off` 时 DSDT（`\_SB.PCI0` 作用域）里不生成 fw_cfg 设备 `QEMU0002`。默认 `on`。
- **`x-acpi-waet=on|off`**：`off` 时不生成 Windows ACPI 模拟设备表 `WAET`。默认 `on`。

### PCI 标识 0004

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/kiln-qemu/images/pci-ids-zh-dark.svg">
  <source media="(prefers-color-scheme: light)" srcset="docs/kiln-qemu/images/pci-ids-zh-light.svg">
  <img alt="补丁 0004：PCI 厂商、设备与子系统 ID 的来源" src="docs/kiln-qemu/images/pci-ids-zh-light.svg" width="100%">
</picture>

- **任意 PCI 设备的 ID。** `x-id-vendor`、`x-id-device`、`x-id-subvendor`、`x-id-subdevice`（16 位，
  默认 `0` 表示不改）是通用的 PCI 设备属性，任何 PCI 类的 `-device` 都能用。它们在设备 realize 时、
  设备模型写完自己的 ID 之后生效。Type 0 设备的子系统 ID 写到 `0x2C` / `0x2E`；Type 1 桥
  （如 `pcie-root-port`）写到 SSVID capability 的 `+4` / `+6`，前提是桥有这个 capability。
- **NVMe。** 在 `nvme` 上，`x-id-vendor` / `x-id-device` 优先于 `use-intel-id`。
- **整机默认子系统 ID。** `-machine q35,x-pci-subvendor-id=0x…,x-pci-subdevice-id=0x…` 修改 QEMU
  分配给所有“设备模型自己没设子系统 ID”的 PCI 设备的默认值（上游为 `0x1AF4:0x1100`）。以这种方式改了
  子系统厂商后，SSVID capability 里仍是 `0x1B36` 或 `0x1AF4`、且没设 `x-id-subvendor` 的桥也改用整机默认值。
  设为 `0` 则不改。
- **HDA 编解码器厂商 ID（始终生效）。** 模拟 HDA 编解码器 ID 的厂商部分是 `0x10ec`，而不是上游的
  `0x1af4`，对所有 `hda-output`、`hda-duplex`、`hda-micro` 都一样（例如默认 `mixer=on` 的
  `hda-duplex` 报 `0x10ec0022`，上游为 `0x1af40022`）。这一项没有参数，是 `hw/audio/hda-codec.c` 里的常量。

### USB 直通输入报告观测与控制桥接 0005

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/kiln-qemu/images/input-bridge-zh-dark.svg">
  <source media="(prefers-color-scheme: light)" srcset="docs/kiln-qemu/images/input-bridge-zh-light.svg">
  <img alt="补丁 0005：输入报告观测与输入控制桥接的数据流" src="docs/kiln-qemu/images/input-bridge-zh-light.svg" width="100%">
</picture>

两部分都是 `usb-host` 的属性，只在 Linux 上编译，不设置套接字路径就不开启。没有路径时不创建任何套接字，
报告原样交给客户机。

- **输入报告观测（`input-report-socket`）。** `usb-host` 在给定路径上监听 `AF_UNIX` `SOCK_STREAM`
  套接字（路径上已有的文件会先删除）。每完成一次中断 IN 传输就发一帧 96 字节：32 字节 `RFI1` 头
  （时间、序号、厂商/产品 ID、总线、地址、端点、长度）加最多 64 字节报告数据。同一时间只服务一个客户端，
  在下一份报告到来时接受连接。发送从不阻塞：没有客户端或套接字写满时丢弃该帧，设备移除时把已发送和已丢弃的数量写进日志。
  `input-report-endpoint` 只观测一个 IN 端点（`0x81`–`0x8f`）；`0`（默认）表示全部。
- **输入控制桥接（`input-control-socket`）。** `usb-host` 绑定一个 `AF_UNIX` `SOCK_DGRAM` 套接字，
  读取 32 字节的 `RFC1` v2 指令：相对 X/Y 位移、主键按下或主键抬起，每条带序号、存活时间（1–500 ms）
  和发出时间。待叠加的位移限制在 ±4096 以内，叠加到所配置中断 IN 端点（`input-control-endpoint`，默认
  `0x81`）的下一份报告上，每份报告每个轴最多 `input-control-max-step`，并在字段取值范围处饱和；
  按住的主键在收到抬起指令或存活时间到期前一直 OR 进按键字节。
- **合成报告。** 有待叠加的位移或按键变化、而设备还没发报告时，桥接会取消正在等待的 IN 传输，
  用最近一份真实报告为模板（X、Y、滚轮清零）叠加后作为应答。
- **报告布局可配置。** 报告长度（1–64）、X/Y 位宽（8、12 或 16 位）、X/Y、滚轮、按键的偏移以及主键掩码都是属性。
  `12` 表示部分高回报率接收器使用的紧凑布局，X 与 Y 共用中间一个字节。布局在设备 realize 时检查；
  不合法时打印警告、桥接保持关闭，设备本身照常工作。
- **计数器。** `input-control-received`、`-applied`、`-rejected`、`-expired`、`-synthetic`、
  `-wake-failures`、`-pending-x`、`-pending-y`、`-last-sequence` 是 QOM 属性，可用 QMP `qom-get` 读取。
- **套接字权限。** 控制套接字以 `0666` 权限创建，谁能发指令取决于它所在目录的权限。

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/kiln-qemu/images/report-layouts-zh-dark.svg">
  <source media="(prefers-color-scheme: light)" srcset="docs/kiln-qemu/images/report-layouts-zh-light.svg">
  <img alt="补丁 0005：默认 16 位布局与紧凑 12 位布局" src="docs/kiln-qemu/images/report-layouts-zh-light.svg" width="100%">
</picture>

## 架构

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/kiln-qemu/images/architecture-zh-dark.svg">
  <source media="(prefers-color-scheme: light)" srcset="docs/kiln-qemu/images/architecture-zh-light.svg">
  <img alt="kiln-qemu 架构：上游标签、按子系统划分的 5 个补丁、一个二进制及其使用方" src="docs/kiln-qemu/images/architecture-zh-light.svg" width="100%">
</picture>

- **源码。** `upstream-v11.1.4` 是导入 QEMU 11.1.4 的单个提交。`patches/` 里每个补丁是其上的一个子系统改动；
  把 5 个补丁 `git am` 到该标签上，得到的代码与 `v1.1.1` 标签相同（见 [开发](#开发)）。
- **补丁。** 两个改 USB 直通（`hw/usb/host-libusb.c`），两个改固件表（SMBIOS、ACPI），一个改 PCI 标识，
  涉及 `pci.c`、x86 机器、NVMe 与 HDA 编解码器。
- **构建。** 一个 `x86_64-softmmu`、启用 KVM 的 `qemu-system-x86_64`，装在 `/opt/kiln-qemu/bin/`，
  `share/qemu` 指向发行版的 `/usr/share/qemu`。
- **使用方。** Kiln 启动 `[qemu] binary` 指定的程序（先看虚拟机自己的，再看 `host.toml`，最后是 `kilnd --qemu`）。
  kiln-hardware-profile 在 `engine = "qemu-next"` 时把 0002–0004 的参数写进启动计划，`engine = "stock"`
  时只写上游参数。0005 的套接字留给你自己的本地程序，Kiln 各仓库都不使用。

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

### 输入桥接如何处理一条控制指令 0005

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

以下输出均来自 v1.1.1 二进制与 `kiln` 命令行，没有启动任何客户机。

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
  <img alt="终端：-device usb-host,help 中补丁 0005 新增的 input-* 属性" src="docs/kiln-qemu/images/term-usb-host-light.svg">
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
`qemu-system-x86_64`）、5 个 `.patch` 文件和 `SHA256SUMS.txt`。

```bash
curl -LO https://github.com/kiln-vm/kiln-qemu/releases/download/v1.1.1/kiln-qemu-v1.1.1-linux-x86_64.tar.gz
curl -LO https://github.com/kiln-vm/kiln-qemu/releases/download/v1.1.1/SHA256SUMS.txt
sha256sum --ignore-missing -c SHA256SUMS.txt
mkdir kiln-qemu-v1.1.1 && tar -xzf kiln-qemu-v1.1.1-linux-x86_64.tar.gz -C kiln-qemu-v1.1.1
sudo install -Dm755 "$(find kiln-qemu-v1.1.1 -type f -name qemu-system-x86_64)" \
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
git checkout v1.1.1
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

版本字符串取自 `git describe`，所以从 `v1.1.1` 标签构建的二进制显示 `11.1.4 (v1.1.1)`。发行版二进制另外做了 `strip`。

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

kiln-hardware-profile 的 `engine = "qemu-next"`（默认值）会生成 0002–0004 的参数，见它的
[README](https://github.com/kiln-vm/kiln-hardware-profile#readme)。

### 直接写在命令行上

这些都是普通的 QEMU 参数，下面的取值只是示例：

```bash
# 0003 / 0004：机器属性
-machine q35,accel=kvm,x-oem-creator-id=ABCD,x-fwcfg-acpi=off,x-acpi-waet=off,\
x-pci-subvendor-id=0x1234,x-pci-subdevice-id=0x5678

# 0002：SMBIOS 机箱与内存
-smbios type=3,chassis-type=3
-smbios type=17,form_factor=13,mem_type=34

# 0004：单设备 ID
-device pcie-root-port,id=rp1,chassis=1,x-id-subvendor=0x1234,x-id-subdevice=0x5678

# 0005：在直通设备上开启观测与控制桥接，使用紧凑 12 位布局
-device usb-host,vendorid=0x1234,productid=0x5678,\
input-report-socket=/run/user/1000/usb-observer.sock,\
input-control-socket=/run/user/1000/usb-control.sock,\
input-control-delta-bits=12,input-control-x-offset=2,input-control-y-offset=3
```

用 `-machine q35,help`、`-device <名称>,help` 查看二进制支持的属性（见 [运行效果](#运行效果)）。

## 参数参考

完整参数说明见 [docs/kiln-qemu/PARAMETERS.md](docs/kiln-qemu/PARAMETERS.md)。

### SMBIOS 0002

| 参数 | 取值 | 不设置时 |
| :--- | :--- | :--- |
| `-smbios type=3,chassis-type=` | SMBIOS 机箱类型，如 `3`、`7`、`9`、`10` | `0x01` Other |
| `-smbios type=17,form_factor=` | 如 `9` DIMM、`13` SODIMM | `0x09` DIMM |
| `-smbios type=17,mem_type=` | 如 `24` DDR3、`26` DDR4、`34` DDR5；同时写入 64 位位宽与 Synchronous 细节 | `0x07` RAM |

### 机器属性 0003 0004

| 属性 | 类型 | 默认 | 作用 |
| :--- | :--- | :--- | :--- |
| `x-oem-creator-id` | 字符串，≤ 4 字节 | `BXPC` | 每张 ACPI 表表头的 Creator ID |
| `x-fwcfg-acpi` | bool | `on` | `off` 时 DSDT 不含 `QEMU0002` |
| `x-acpi-waet` | bool | `on` | `off` 时不生成 `WAET` |
| `x-pci-subvendor-id` | uint16 | `0x1AF4` | 默认子系统厂商 ID；`0` 不改 |
| `x-pci-subdevice-id` | uint16 | `0x1100` | 默认子系统 ID；`0` 不改 |

### PCI 设备属性 0004

| 属性 | 类型 | 默认 | 写入位置 |
| :--- | :--- | :--- | :--- |
| `x-id-vendor` | uint16 | `0`（不改） | 厂商 ID `0x00` |
| `x-id-device` | uint16 | `0`（不改） | 设备 ID `0x02` |
| `x-id-subvendor` | uint16 | `0`（不改） | `0x2C`（Type 0）或 SSVID `+4`（Type 1） |
| `x-id-subdevice` | uint16 | `0`（不改） | `0x2E`（Type 0）或 SSVID `+6`（Type 1） |

### usb-host 属性 0005 仅 Linux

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

实际只读（用 `qom-get` 读取）：`input-control-pending-x`、`-pending-y`、`-last-sequence`、
`-received`、`-applied`、`-rejected`、`-expired`、`-synthetic`、`-wake-failures`。

### 帧格式 0005

所有字段均为小端。时间是 QEMU `QEMU_CLOCK_REALTIME` 的纳秒数，在 Linux 上即 `CLOCK_MONOTONIC`。

观测帧，96 字节：

| 偏移 | 字段 | 类型 | 值 |
| :--- | :--- | :--- | :--- |
| 0 | magic | u32 | `RFI1`（`0x31494652`） |
| 4 | version | u16 | `1` |
| 6 | header_size | u16 | `32` |
| 8 | timestamp_ns | u64 | 报告复制出去的时刻 |
| 16 | sequence | u64 | 每份报告都计数，无论发出还是丢弃 |
| 24 | vendor_id、product_id | u16、u16 | 取自设备描述符 |
| 28 | bus_num、device_addr | u8、u8 | 宿主机总线与地址 |
| 30 | endpoint | u8 | IN 端点，如 `0x81` |
| 31 | length | u8 | `data` 中有效字节数，≤ 64 |
| 32 | data | 64 字节 | 客户机看到的报告，不足补零 |

控制指令，32 字节：

| 偏移 | 字段 | 类型 | 规则 |
| :--- | :--- | :--- | :--- |
| 0 | magic | u32 | `RFC1`（`0x31434652`） |
| 4 | version | u16 | `2` |
| 6 | command_size | u16 | `32` |
| 8 | sequence | u64 | 非零，且大于上一条被接受的序号 |
| 16 | delta_x、delta_y | i16、i16 | 只在标志 `0x0001` 时可非零 |
| 20 | ttl_ms | u16 | 1–500 |
| 22 | flags | u16 | 恰好一个：`0x0001` 叠加位移、`0x0002` 主键按下、`0x0004` 主键抬起 |
| 24 | issued_at_ns | u64 | 非零，最多比 QEMU 时钟超前 5 ms |

## 生态

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/kiln-qemu/images/ecosystem-zh-dark.svg">
  <source media="(prefers-color-scheme: light)" srcset="docs/kiln-qemu/images/ecosystem-zh-light.svg">
  <img alt="Kiln 生态" src="docs/kiln-qemu/images/ecosystem-zh-light.svg" width="100%">
</picture>

| 仓库 | 角色 | 最新版本 | 语言 |
| :--- | :--- | :--- | :--- |
| [kiln](https://github.com/kiln-vm/kiln) | 编排器：`kilnd` 守护进程 + `kiln` 命令行 | v0.9.3 | Rust |
| [kiln-qemu](https://github.com/kiln-vm/kiln-qemu) | QEMU 11.1.4 + 5 个子系统补丁 | v1.1.1 | C |
| [kiln-ovmf](https://github.com/kiln-vm/kiln-ovmf) | 动态 OEM UEFI 固件（edk2-stable202611） | v1.1.1 | EDK II / Python |
| [kiln-hardware-profile](https://github.com/kiln-vm/kiln-hardware-profile) | Plan v2 插件：一致的 OEM 硬件身份 | v1.2.1 | Python |
| [kiln-vm-check](https://github.com/kiln-vm/kiln-vm-check) | Windows 客户机身份与一致性检查工具 | v1.2.0 | Go |

## 文档

- [docs/kiln-qemu/PARAMETERS.md](docs/kiln-qemu/PARAMETERS.md)：所有新增参数。
- [docs/kiln-qemu/CHANGELOG.md](docs/kiln-qemu/CHANGELOG.md)：v1.0.0、v1.1.0、v1.1.1 的变更。
- [patches/](patches/)：5 个补丁及其提交说明。
- [README.rst](README.rst) 与 [docs/](docs/)：上游 QEMU 自带的文档（英文）。
- [Releases](https://github.com/kiln-vm/kiln-qemu/releases)：各版本的二进制、补丁与校验值。

## 开发

补丁集按“每个子系统一个提交”维护在上游标签之上，后续修复并入它所修的那个补丁（0001 合并了 `fbcc2ece6`
与 `e4aeac842`，0005 合并了 `d5a8ab524`、`7908fdaa6` 与 `81ca850a2`）。

```mermaid
flowchart LR
    A["导入新上游<br/>标签 upstream-vX"] --> B["git am patches/*.patch<br/>解决冲突"]
    B --> C["构建与测试<br/>configure + ninja"]
    C --> D["按子系统合并修复<br/>git format-patch"]
    D --> E["git am 到干净标签<br/>与发行版对比"]
    E --> F["打标签，发布二进制、<br/>补丁与 SHA256SUMS"]
```

确认导出的补丁集能还原发行版源码（在仓库根目录执行）：

```bash
git worktree add -b series-check ../series-check upstream-v11.1.4
cd ../series-check
git am ../kiln-qemu/patches/*.patch
git diff --shortstat upstream-v11.1.4
git diff --quiet v1.1.1 -- . ':!patches' ':!docs/kiln-qemu' ':!README*' && echo identical
```

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/kiln-qemu/images/term-series-check-dark.svg">
  <source media="(prefers-color-scheme: light)" srcset="docs/kiln-qemu/images/term-series-check-light.svg">
  <img alt="终端：把补丁 0001 到 0005 git am 到 upstream-v11.1.4 后与 v1.1.1 源码一致" src="docs/kiln-qemu/images/term-series-check-light.svg">
</picture>

## 目录结构

只列出与上游 QEMU 不同的部分：

```text
kiln-qemu/
├── patches/                     # 0001–0005，基于 upstream-v11.1.4 的 git format-patch
├── docs/kiln-qemu/
│   ├── PARAMETERS.md            # 参数参考
│   ├── CHANGELOG.md             # 版本变更
│   └── images/                  # README 配图（浅色/深色 SVG）
├── hw/usb/host-libusb.c         # 0001、0005
├── hw/smbios/smbios.c           # 0002
├── hw/acpi/aml-build.c          # 0003
├── hw/i386/acpi-build.c         # 0003
├── hw/i386/x86.c                # 0003、0004
├── hw/pci/pci.c                 # 0004
├── hw/nvme/ctrl.c               # 0004
├── hw/audio/hda-codec.c         # 0004
├── include/hw/…                 # 0003、0004 的头文件
├── README.md                    # 英文说明
└── README.zh-CN.md              # 本文件
```

## 许可证

QEMU 整体以 GNU 通用公共许可证第 2 版（GPL-2.0）发布，各文件可带有与之兼容的单独许可。详见
[LICENSE](LICENSE)、[COPYING](COPYING) 与 [COPYING.LIB](COPYING.LIB)。补丁按相同条款分发。
