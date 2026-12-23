# kiln-qemu

English | [简体中文](README.zh-CN.md)

**`kiln-qemu`** is a cleanly structured QEMU distribution for [Kiln](https://github.com/kiln-vm/kiln) and [kiln-hardware-profile](https://github.com/kiln-vm/kiln-hardware-profile), built on upstream **`QEMU v11.1.4`** (tag `upstream-v11.1.4`).

Changes are organized by subsystem as cohesive, opt-in patches with 100% upstream-compatible default behavior, exported in [patches/](patches/) as standard `git format-patch` files for transparent review, selective builds, and clean upstream rebasing.

> **Upstream Baseline:** `QEMU v11.1.4` (`upstream-v11.1.4`) · **Default Install Prefix:** `/opt/kiln-qemu`

---

## Architecture

![kiln-qemu Architecture](docs/kiln-qemu/architecture.svg)

---

## Patch Maintenance & Deployment Flow

```mermaid
flowchart LR
    A["Upstream Tag<br/>upstream-v11.1.4"] --> B["Subsystem Patches<br/>patches/ (format-patch)"]
    B --> C["Minimal x86_64-softmmu Build<br/>configure + ninja"]
    C --> D["/opt/kiln-qemu/bin/qemu-system-x86_64<br/>+ share/qemu symlink"]
    D --> E["kiln host qemu<br/>&amp; host.toml [qemu] binary"]
```

---

## Core Hardware-Compatibility Patch Matrix

All flags below are strictly opt-in; when omitted, QEMU preserves identical upstream `v11.1.4` behavior.

| Patch | Subsystem | Key Capabilities |
| :--- | :--- | :--- |
| **0001** | USB (`host-libusb`) | Returns `STALL` on invalid `SET_CONFIGURATION` per USB 2.0 §9.4.7, resolving enumeration failures on 4K/8K high-polling-rate USB HID peripherals; a valid `SET_CONFIGURATION` claims the interfaces again as upstream does, so devices (e.g. USB microphones) work after being unplugged and plugged back in |
| **0002** | SMBIOS (`smbios.c`) | Adds `chassis-type` to `-smbios type=3`; adds `form_factor` (`9=DIMM`, `13=SODIMM`) and `mem_type` (`24=DDR3`, `26=DDR4`, `34=DDR5`) to `-smbios type=17` |
| **0003** | ACPI (`x86` / `acpi-build`) | Adds `-machine` properties `x-oem-creator-id` (4-byte Creator ID), `x-fwcfg-acpi=off` (omit `QEMU0002`), and `x-acpi-waet=off` (omit `WAET`) |
| **0004** | PCI / Q35 / HDA | Adds generic per-device `x-id-vendor` / `x-id-device` / `x-id-subvendor` / `x-id-subdevice`, Type-1 PCIe bridge `PCI_CAP_ID_SSVID` override (clears `0x1B36`), Q35 global `x-pci-subvendor-id` / `x-pci-subdevice-id`, and Realtek HDA vendor support |

For the complete parameter reference, exported patch series, and full version history, see [patches/](patches/), [docs/kiln-qemu/PARAMETERS.md](docs/kiln-qemu/PARAMETERS.md), and [docs/kiln-qemu/CHANGELOG.md](docs/kiln-qemu/CHANGELOG.md).

---

## Build & Install

### 1. Install Build Dependencies

- **Arch / CachyOS**:
  ```bash
  sudo pacman -S --needed base-devel ninja meson python git pkgconf \
    glib2 pixman libslirp libusb libseccomp libaio liburing libcap-ng gnutls zstd numactl qemu-common
  ```
- **Ubuntu / Debian**:
  ```bash
  sudo apt install -y build-essential ninja-build meson pkg-config python3 python3-venv git \
    libglib2.0-dev libpixman-1-dev libslirp-dev libusb-1.0-0-dev libseccomp-dev \
    libaio-dev liburing-dev libcap-ng-dev libgnutls28-dev libzstd-dev libnuma-dev qemu-system-data
  ```

### 2. Configure, Compile & Install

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

### 3. Configure in Kiln

Point `/etc/kiln/host.toml` to the installed binary:

```toml
[qemu]
binary = "/opt/kiln-qemu/bin/qemu-system-x86_64"
```

Verify detection with Kiln:

```bash
kiln host qemu
```

---

## Repository Additions

```text
kiln-qemu/
├── docs/kiln-qemu/
│   ├── architecture.svg    # Patch architecture diagram
│   ├── PARAMETERS.md       # Full QEMU CLI parameter reference
│   └── CHANGELOG.md        # Release & patch changelog
├── patches/                # Exported git format-patch series on upstream-v11.1.4
├── README.md               # English documentation (default)
└── README.zh-CN.md         # Simplified Chinese documentation
```
