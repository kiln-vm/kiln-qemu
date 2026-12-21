# kiln-qemu

面向 [Kiln](https://github.com/Renolis-Lyle/kiln) 与 [kiln-hardware-profile](https://github.com/Renolis-Lyle/kiln-hardware-profile) 的纯净定制 QEMU 发行源码仓库，基于上游 **`QEMU v11.1.4`**（标签 `upstream-v11.1.4`）。

所有改动按子系统收口为 **5 个高内聚、零侵入、默认行为 100% 兼容上游的独立补丁**，同时在 [patches/](patches/) 目录完整导出为标准 `git format-patch` 文件，便于独立审阅、单补丁裁剪及后续跟随上游版本 `rebase`。

## 补丁清单（`upstream-v11.1.4..v1.1.0`）

| 补丁 | 模块 | 核心能力 |
| :--- | :--- | :--- |
| **0001** | USB (`host-libusb`) | 遵循 USB 2.0 §9.4.7 对非法 `SET_CONFIGURATION` 返回 `STALL`，解决 4K/8K 高回报率 USB HID 外设枚举异常 |
| **0002** | SMBIOS (`smbios.c`) | `-smbios type=3` 新增 `chassis-type`；`-smbios type=17` 新增 `form_factor`（`9=DIMM` / `13=SODIMM`）与 `mem_type`（`24=DDR3` / `26=DDR4` / `34=DDR5`） |
| **0003** | ACPI (`x86` / `acpi-build`) | `-machine` 新增 `x-oem-creator-id`（4 字节 Creator ID）、`x-fwcfg-acpi=off`（隐藏 `QEMU0002`）与 `x-acpi-waet=off`（关闭 `WAET` 表） |
| **0004** | PCI / Q35 / HDA | 全设备通用 `x-id-vendor / device / subvendor / subdevice`、Type 1 PCIe 桥 `PCI_CAP_ID_SSVID` 覆写（清零 `0x1B36`）、Q35 全局 `x-pci-subvendor-id / subdevice-id` 及 Realtek HDA 厂商支持 |
| **0005** | USB (`host-libusb`) | 新增 `input-report-socket`（`AF_UNIX SOCK_STREAM` 输入报告观测服务端）与 `input-control-socket`（`AF_UNIX SOCK_DGRAM` 输入控制桥接，支持 8/12/16-bit 有符号 X/Y 位移及紧凑 12-bit 高回报率鼠标报告） |

完整参数参考见 [docs/kiln-qemu/PARAMETERS.md](docs/kiln-qemu/PARAMETERS.md)，版本记录见 [docs/kiln-qemu/CHANGELOG.md](docs/kiln-qemu/CHANGELOG.md)。

## 编译与安装

```bash
mkdir -p build && cd build
../configure --prefix=/opt/kiln-qemu --target-list=x86_64-softmmu \
  --enable-kvm --enable-libusb --enable-linux-aio --enable-linux-io-uring \
  --enable-seccomp --enable-cap-ng --enable-gnutls --enable-zstd --enable-tpm \
  --enable-slirp --enable-spice --enable-numa --enable-pie \
  --disable-docs --disable-guest-agent --disable-user --disable-tools \
  --disable-gtk --disable-sdl --enable-vnc --disable-werror
ninja -j"$(nproc)" qemu-system-x86_64
sudo install -Dm755 qemu-system-x86_64 /opt/kiln-qemu/bin/qemu-system-x86_64
sudo mkdir -p /opt/kiln-qemu/share && sudo ln -sfn /usr/share/qemu /opt/kiln-qemu/share/qemu
```

在 Kiln 的 `host.toml` 中指定：

```toml
[qemu]
binary = "/opt/kiln-qemu/bin/qemu-system-x86_64"
```
