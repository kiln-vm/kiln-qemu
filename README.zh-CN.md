# kiln-qemu

[English](README.md) | 简体中文

**`kiln-qemu`** 是面向 [Kiln](https://github.com/kiln-vm/kiln) 与 [kiln-hardware-profile](https://github.com/kiln-vm/kiln-hardware-profile) 的定制 QEMU 发行源码仓库，基于上游 **`QEMU v11.1.4`**（标签 `upstream-v11.1.4`）。

全部定制改动按子系统收口为高内聚、默认行为 100% 兼容上游的独立补丁，并在 [patches/](patches/) 目录完整导出为标准 `git format-patch` 文件，便于独立审阅、按需裁剪及后续跟随上游版本 `rebase`。

> **上游基线：** `QEMU v11.1.4`（`upstream-v11.1.4`）· **默认安装前缀：** `/opt/kiln-qemu`

---

## 补丁架构

![kiln-qemu 补丁架构图](docs/kiln-qemu/architecture.svg)

---

## 维护与构建流程

```mermaid
flowchart LR
    A["上游基线标签<br/>upstream-v11.1.4"] --> B["子系统补丁集<br/>patches/ (format-patch)"]
    B --> C["精简 x86_64-softmmu 编译<br/>configure + ninja"]
    C --> D["/opt/kiln-qemu/bin/qemu-system-x86_64<br/>+ share/qemu 数据目录软链"]
    D --> E["kiln host qemu 检测<br/>与 host.toml [qemu] 配置"]
```

---

## 核心硬件兼容补丁矩阵

以下所有扩展参数均为按需显式启用；未传递对应参数时，行为与原版 `QEMU v11.1.4` 完全一致。

| 补丁 | 子系统 | 核心能力 |
| :--- | :--- | :--- |
| **0001** | USB (`host-libusb`) | 遵循 USB 2.0 §9.4.7 对非法 `SET_CONFIGURATION` 返回 `STALL`，解决 4K/8K 高回报率 USB HID 外设枚举异常；合法的 `SET_CONFIGURATION` 照常重新占用接口，设备拔掉再插回后（如 USB 麦克风）能正常工作 |
| **0002** | SMBIOS (`smbios.c`) | `-smbios type=3` 新增 `chassis-type`；`-smbios type=17` 新增 `form_factor`（`9=DIMM` / `13=SODIMM`）与 `mem_type`（`24=DDR3` / `26=DDR4` / `34=DDR5`） |
| **0003** | ACPI (`x86` / `acpi-build`) | `-machine` 新增 `x-oem-creator-id`（4 字节 Creator ID）、`x-fwcfg-acpi=off`（隐藏 `QEMU0002`）与 `x-acpi-waet=off`（关闭 `WAET` 表） |
| **0004** | PCI / Q35 / HDA | 全设备通用 `x-id-vendor` / `x-id-device` / `x-id-subvendor` / `x-id-subdevice`、Type 1 PCIe 桥 `PCI_CAP_ID_SSVID` 覆写（清零 `0x1B36`）、Q35 全局 `x-pci-subvendor-id` / `x-pci-subdevice-id` 及 Realtek HDA 厂商支持 |

完整参数说明、全部导出补丁与版本变更记录见 [patches/](patches/)、[docs/kiln-qemu/PARAMETERS.md](docs/kiln-qemu/PARAMETERS.md) 与 [docs/kiln-qemu/CHANGELOG.md](docs/kiln-qemu/CHANGELOG.md)。

---

## 编译与安装

### 1. 安装构建依赖

- **Arch / CachyOS**：
  ```bash
  sudo pacman -S --needed base-devel ninja meson python git pkgconf \
    glib2 pixman libslirp libusb libseccomp libaio liburing libcap-ng gnutls zstd numactl qemu-common
  ```
- **Ubuntu / Debian**：
  ```bash
  sudo apt install -y build-essential ninja-build meson pkg-config python3 python3-venv git \
    libglib2.0-dev libpixman-1-dev libslirp-dev libusb-1.0-0-dev libseccomp-dev \
    libaio-dev liburing-dev libcap-ng-dev libgnutls28-dev libzstd-dev libnuma-dev qemu-system-data
  ```

### 2. 配置、编译与安装

```bash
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

### 3. 在 Kiln 中指定使用

编辑 `/etc/kiln/host.toml`：

```toml
[qemu]
binary = "/opt/kiln-qemu/bin/qemu-system-x86_64"
```

使用 Kiln 验证识别结果：

```bash
kiln host qemu
```

---

## 仓库新增文档结构

```text
kiln-qemu/
├── docs/kiln-qemu/
│   ├── architecture.svg    # 补丁架构图
│   ├── PARAMETERS.md       # 完整 QEMU 扩展参数参考
│   └── CHANGELOG.md        # 发行版与补丁更新日志
├── patches/                # 基于 upstream-v11.1.4 导出的 git format-patch 补丁集
├── README.md               # 英文主文档（默认）
└── README.zh-CN.md         # 简体中文文档
```
