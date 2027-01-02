<div align="center">

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/kiln-qemu/images/banner-dark.svg">
  <source media="(prefers-color-scheme: light)" srcset="docs/kiln-qemu/images/banner-light.svg">
  <img alt="kiln-qemu — QEMU 11.1.4 plus four reviewable patches, one per category" src="docs/kiln-qemu/images/banner-light.svg" width="100%">
</picture>

<p>
  <a href="https://github.com/kiln-vm/kiln-qemu/releases"><img alt="Release" src="https://img.shields.io/github/v/release/kiln-vm/kiln-qemu?style=flat-square&color=1d4ed8"></a>
  <a href="LICENSE"><img alt="License" src="https://img.shields.io/badge/license-GPL--2.0-blue?style=flat-square"></a>
  <img alt="Upstream" src="https://img.shields.io/badge/upstream-QEMU%2011.1.4-555?style=flat-square">
  <img alt="Patches" src="https://img.shields.io/badge/patches-4-1d4ed8?style=flat-square">
  <img alt="Platform" src="https://img.shields.io/badge/platform-Linux%20x86__64%20%C2%B7%20KVM-555?style=flat-square">
</p>

<p><b>English</b> · <a href="README.zh-CN.md">简体中文</a></p>

<p>
  <a href="#overview">Overview</a> ·
  <a href="#features">Features</a> ·
  <a href="#architecture">Architecture</a> ·
  <a href="#how-it-works">How it works</a> ·
  <a href="#installation">Installation</a> ·
  <a href="#reference">Reference</a> ·
  <a href="#ecosystem">Ecosystem</a>
</p>

</div>

**kiln-qemu** is upstream QEMU 11.1.4 with four patches, one per category: USB fixes, hardware
identity, USB input and AMD virtualization. They are kept as reviewable `git format-patch` files in
[`patches/`](patches/). It is the QEMU that
[Kiln](https://github.com/kiln-vm/kiln) launches and that
[kiln-hardware-profile](https://github.com/kiln-vm/kiln-hardware-profile) writes options for:
SMBIOS chassis and memory fields, ACPI header and table switches, PCI ID overrides, a USB
passthrough fix, an input report bridge for passed-through USB devices, and the AMD IOMMU and
AMD-V that the guest sees. If you build QEMU
for Kiln, this repository replaces a pile of local edits with one tagged tree and one patch series.

> [!TIP]
> **Recommended setup: the full kiln-vm stack.** Run VMs with [Kiln](https://github.com/kiln-vm/kiln), use
> [kiln-qemu](https://github.com/kiln-vm/kiln-qemu) as the QEMU binary and [kiln-ovmf](https://github.com/kiln-vm/kiln-ovmf) as the UEFI
> firmware, add [kiln-hardware-profile](https://github.com/kiln-vm/kiln-hardware-profile) for a coherent OEM hardware
> identity, and check the result inside Windows with [kiln-vm-check](https://github.com/kiln-vm/kiln-vm-check). Each
> part also works on its own with stock QEMU and OVMF, but only together does one identity reach
> SMBIOS, ACPI, PCI and the firmware: kiln-qemu patch 0002 adds the QEMU options
> kiln-hardware-profile writes, and kiln-ovmf applies the identity to the tables the firmware
> builds itself.

## Overview

The tree is upstream QEMU v11.1.4 (tag `upstream-v11.1.4`) with the four patches applied and the
Kiln documentation added. Everything that patches 0002–0004 add has its own option and stays as
upstream until you set it. Only 0001 has no option and is always active: it fixes two bugs in the
USB part of upstream.

| | |
| :--- | :--- |
| Version | `v1.2.2` (2026-12-29), binary reports `QEMU emulator version 11.1.4 (v1.2.2)` |
| Upstream base | QEMU `v11.1.4`, tag `upstream-v11.1.4` (commit `6d7abfe5d`) |
| Patch series | 4 patches, 24 files, +1999 / −35 lines against the upstream tag |
| Build | `x86_64-softmmu` only, KVM, installed to `/opt/kiln-qemu` |
| Language | C |
| Platform | Linux x86_64 host; patch 0003 is Linux only |
| Licence | GPL-2.0, as upstream QEMU ([LICENSE](LICENSE)) |
| Related | [kiln](https://github.com/kiln-vm/kiln) · [kiln-hardware-profile](https://github.com/kiln-vm/kiln-hardware-profile) · [kiln-ovmf](https://github.com/kiln-vm/kiln-ovmf) · [kiln-vm-check](https://github.com/kiln-vm/kiln-vm-check) |

| Patch | Category | Subsystem | Files | Adds | Since |
| :--- | :--- | :--- | :--- | :--- | :--- |
| [0001](patches/0001-hw-usb-fix-invalid-SET_CONFIGURATION-and-late-isochr.patch) | USB fixes | USB passthrough | `hw/usb/host-libusb.c` | `SET_CONFIGURATION` fix (no option) | v1.0.0, reworked v1.1.1 |
| | | USB controller | `hw/usb/hcd-xhci.c`, `usb-hcd-xhci-test.c` | late sound packets are sent at once (no option) | v1.2.2 |
| [0002](patches/0002-hw-add-options-for-SMBIOS-ACPI-PCI-and-HDA-identity.patch) | Hardware identity | SMBIOS | `smbios.c`, `smbios.h`, `fw_cfg.c`, `qemu-options.hx` | `chassis-type`, `processor-*`, `error-correction`, `form_factor`, `mem_type`, … | v1.0.0, extended v1.1.4 |
| | | ACPI | `aml-build.c`, `acpi-build.c`, `x86.c` | `x-oem-creator-id`, `x-fwcfg-acpi`, `x-acpi-waet` | v1.0.0 |
| | | PCI / HDA | `pci.c`, `x86.c`, `nvme/ctrl.c`, `hda-codec.c` | `x-id-*`, `x-pci-subvendor-id`, `x-pci-subdevice-id` | v1.0.0, extended v1.1.4 |
| [0003](patches/0003-usb-host-add-input-report-observer-and-input-control.patch) | USB input | USB passthrough | `hw/usb/host-libusb.c` | `input-report-*`, `input-control-*` | v1.1.0, fixed v1.1.2 |
| [0004](patches/0004-x86-amd-add-x-slot-alias-to-amd-iommu-and-x-svm-asid.patch) | AMD virtualization | AMD IOMMU | `amd_iommu.c`, `acpi-build.c`, `qemu-options.hx`, `amd-iommu-test.c` | `x-slot-alias` | v1.2.0 |
| | | x86 CPU | `target/i386/cpu.c`, `test-x86-cpuid-compat.c` | `x-svm-asids` | v1.2.0 |

What belongs in each category, and where something new goes: [Patch categories](#patch-categories).

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/kiln-qemu/images/patch-matrix-dark.svg">
  <source media="(prefers-color-scheme: light)" srcset="docs/kiln-qemu/images/patch-matrix-light.svg">
  <img alt="Patch matrix: subsystems touched and options added by patches 0001 to 0004" src="docs/kiln-qemu/images/patch-matrix-light.svg" width="100%">
</picture>

## Features

### USB passthrough: SET_CONFIGURATION (0001)

- **STALL for an unsupported configuration.** When the guest sends `SET_CONFIGURATION` with a
  non-zero `bConfigurationValue` that the device does not have, `usb-host` answers `STALL`, as
  USB 2.0 §9.4.7 requires, and leaves the claimed interfaces and in-flight transfers alone.
  Upstream releases the interfaces before it finds out that the value is invalid: a device with
  one configuration still gets a success reply, and one with several loses its interfaces until
  the guest configures it again. The patch was written for 4K/8K polling-rate USB mice and
  keyboards that failed to enumerate in Windows guests.
- **Every valid SET_CONFIGURATION configures the device again (v1.1.1).** A valid value, even the
  current one, frees the isochronous rings of the old endpoints (as `SET_INTERFACE` does),
  releases the interfaces, sets the configuration and claims the interfaces again, as upstream
  does. v1.0.0–v1.1.0 returned early when the value equalled `udev->configuration`; that field
  outlived an unplug, so after a replug the interfaces were never claimed, the next
  `SET_INTERFACE` failed with `LIBUSB_ERROR_NOT_FOUND` and devices such as USB microphones stayed
  dead in the guest.
- **Clean state on release.** `usb_host_release_interfaces()` now also clears `configuration`,
  `ninterfaces` and `altsetting[]`, the fields `usb_host_claim_interfaces()` sets, so a stale
  alternate setting cannot trip the assertion in `usb_host_ep_update()` when a device is opened
  again.
- **No main-loop stall.** `SET_CONFIGURATION` no longer calls `usb_host_abort_xfers()`
  synchronously: releasing the interfaces already ends their transfers, and the wait could stop
  the main loop for up to 250 ms.

This fix has no option; it applies to every `usb-host` device.

### USB sound no longer stops for two seconds (0001)

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/kiln-qemu/images/late-packets-dark.svg">
  <source media="(prefers-color-scheme: light)" srcset="docs/kiln-qemu/images/late-packets-light.svg">
  <img alt="Patch 0001: how long USB sound stops when the guest stands still for 136 ms, upstream and with the fix" src="docs/kiln-qemu/images/late-packets-light.svg" width="100%">
</picture>

- **The cause.** USB sound is sent as one packet per millisecond, and Windows writes into each
  packet the millisecond in which it has to go out. That number, the Frame ID, has only 11 bits
  and comes around every 2048 ms. Upstream takes a packet that is more than 32 ms late for one of
  the next round and waits for that. So when the guest or QEMU stands still for a moment, headset
  and microphone go silent for two seconds. Right after the number has come around, 1 ms is enough.
- **Late packets are now sent at once.** The specification of the USB controller (xHCI §4.11.2.5)
  allows software to schedule at most 895 ms ahead, so a number beyond that has already passed.
  Packets that are not due yet wait for their time, as upstream does.
- **A long backlog is sent as well.** Upstream handles at most 256 packets in one go. The rest
  follows in the next 0.125 ms without another notification from the guest, unless the guest stops
  the endpoint.

While the guest stands still there is still no sound; the fix removes the two seconds on top of
that. It has no option and applies to every USB device on `qemu-xhci` and `nec-usb-xhci`.

### SMBIOS fields (0002)

- **`-smbios type=3,chassis-type=<n>`** sets the chassis type byte of the Type 3 table (offset
  `0x05`), for example `3` Desktop, `7` Tower, `9` Laptop, `10` Notebook. Unset, it stays
  `0x01` (Other), as upstream.
- **`-smbios type=4,processor-characteristics=auto`** makes the characteristics word of the Type 4
  table (offset `0x26`) describe the CPU the guest gets (x86 only): 64-bit, multi-core, hardware
  thread, execute protection and enhanced virtualization (SVM or VMX) are each set only if the CPU
  model and topology have them. With 8 cores, 2 threads per core and SVM the value is `0x7C`.
  Unset, it stays `0x02` (Unknown), as upstream.
- **Each characteristic on its own.** `processor-64bit`, `processor-multi-core`,
  `processor-hw-thread`, `processor-nx`, `processor-virt` and `processor-power-control` (`on|off`)
  set one bit each, alone or together with `auto`; an option that is given always wins.
- **`-smbios type=16,error-correction=<n>`** sets the memory error correction type of the Type 16
  table, for example `3` none or `5` single-bit ECC. Unset, it stays `6` (multi-bit ECC), as
  upstream.
- **`-smbios type=17,form_factor=<n>`** sets the memory device form factor, for example `9` DIMM
  or `13` SODIMM. Unset, it stays `0x09` (DIMM).
- **`-smbios type=17,mem_type=<n>`** sets the memory type, for example `24` DDR3, `26` DDR4,
  `34` DDR5. With it alone, the table reports a 64-bit total and data width and the type detail
  `0x0080` (Synchronous). Unset, the type stays `0x07` (RAM) with type detail `0x02` (Other), as
  upstream.
- **`total_width`, `data_width`, `type_detail`** (also on `type=17`) set the widths and the type
  detail on their own, for example `total_width=72` for a module with ECC.

### ACPI: table header and optional tables (0002)

These are properties of the x86 machine, so they go on `-machine q35,...`.

- **`x-oem-creator-id=<up to 4 bytes>`** replaces the Creator ID in the header of every ACPI
  table QEMU builds. Shorter values are padded with spaces; longer values are rejected with an
  error. Default `BXPC`. It sits next to the upstream `x-oem-id` and `x-oem-table-id`.
- **`x-fwcfg-acpi=on|off`**: `off` omits the fw_cfg device (`QEMU0002`) from the DSDT
  (`\_SB.PCI0` scope). Default `on`.
- **`x-acpi-waet=on|off`**: `off` does not build the Windows ACPI Emulated Devices Table (`WAET`).
  Default `on`.

### PCI identity (0002)

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/kiln-qemu/images/pci-ids-dark.svg">
  <source media="(prefers-color-scheme: light)" srcset="docs/kiln-qemu/images/pci-ids-light.svg">
  <img alt="Patch 0002: sources of PCI vendor, device and subsystem IDs" src="docs/kiln-qemu/images/pci-ids-light.svg" width="100%">
</picture>

- **Per-device IDs on every PCI device.** `x-id-vendor`, `x-id-device`, `x-id-subvendor` and
  `x-id-subdevice` (16-bit, default `0` = keep) are generic PCI device properties, so they work on
  any `-device` that is a PCI device. They are applied when the device is realized, after the
  device model has set its own IDs. On a Type 0 device the subsystem IDs go to `0x2C` / `0x2E`; on
  a Type 1 bridge (for example `pcie-root-port`) they go to the SSVID capability at `+4` / `+6`,
  if the bridge has one.
- **NVMe.** On `nvme`, `x-id-vendor` / `x-id-device` take precedence over `use-intel-id`; with only
  one of them set, the other ID keeps its value.
- **Machine-wide subsystem default.** `-machine q35,x-pci-subvendor-id=0x…,x-pci-subdevice-id=0x…`
  changes the subsystem ID that QEMU gives every PCI device whose model does not set one
  (upstream `0x1AF4:0x1100`). When the subsystem vendor is changed this way, bridges whose SSVID
  capability still holds `0x1B36` or `0x1AF4`, and that have no `x-id-subvendor`, get the machine
  default as well. `0` leaves the default alone.
- **HDA codec IDs.** `hda-output`, `hda-duplex` and `hda-micro` have the same four options, for the
  vendor and device halves of the codec ID and of the subsystem ID. Unset, they stay as upstream:
  `hda-duplex` with the default `mixer=on` reports `0x1af40022` for both.

### USB passthrough: input report observer and control bridge (0003)

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/kiln-qemu/images/input-bridge-dark.svg">
  <source media="(prefers-color-scheme: light)" srcset="docs/kiln-qemu/images/input-bridge-light.svg">
  <img alt="Patch 0003: data flow of the input report observer and the input control bridge" src="docs/kiln-qemu/images/input-bridge-light.svg" width="100%">
</picture>

Both parts are `usb-host` properties, built only on Linux, and off until a socket path is set.
Without a path no socket is created and reports reach the guest unchanged.

- **Input report observer (`input-report-socket`).** `usb-host` listens on an `AF_UNIX`
  `SOCK_STREAM` socket at the given path (an existing file there is removed first). For every
  completed interrupt IN transfer it sends one 96-byte frame: a 32-byte `RFI1` header (time,
  sequence, vendor/product ID, bus, address, endpoint, length) and up to 64 bytes of the report.
  One client at a time is served, others wait. Sends never block: a frame is dropped when no
  client is connected or the socket is full, the connection stays open, and the sent/dropped
  counts are logged when the device goes away. `input-report-endpoint` limits the frames to one
  IN endpoint (`0x81`–`0x8f`); `0` (default) means all.
- **Input control bridge (`input-control-socket`).** `usb-host` binds an `AF_UNIX` `SOCK_DGRAM`
  socket and reads 32-byte `RFC1` v2 commands: a relative X/Y motion, a primary-button down, or a
  primary-button up, each with a sequence number, a time-to-live (1–500 ms) and an issue time.
  Pending motion is kept within ±4096 and added to the next report from the configured interrupt
  IN endpoint (`input-control-endpoint`, default `0x81`), at most `input-control-max-step` per
  axis per report and saturating at the field's range; a held primary button is OR-ed into the
  buttons byte until an up command or the TTL ends it, also while the device is idle.
- **Synthetic reports.** If motion or a button change is pending and the device has not sent a
  report, the bridge cancels the waiting IN transfer and answers it with a report built from the
  last real report, with X, Y and wheel set to zero and the pending values applied, until the
  pending motion is used up.
- **Configurable layout.** Report length (1–64), X/Y width (8, 12 or 16 bits), X/Y, wheel and
  buttons offsets, and the primary-button mask are properties. `12` selects the packed layout
  used by some high polling-rate receivers, where X and Y share a middle byte. The layout is
  checked when the device is realized; an invalid one logs a warning and leaves the bridge off,
  the device itself keeps working.
- **Counters.** `input-control-received`, `-applied`, `-rejected`, `-expired`, `-synthetic`,
  `-wake-failures`, `-pending-x`, `-pending-y` and `-last-sequence` are QOM properties that can be
  read with QMP `qom-get`.
- **Socket permissions.** Both sockets are created with mode `0666`, so who can use them is
  decided by the permissions of the directory you put them in.

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/kiln-qemu/images/report-layouts-dark.svg">
  <source media="(prefers-color-scheme: light)" srcset="docs/kiln-qemu/images/report-layouts-light.svg">
  <img alt="Patch 0003: default 16-bit and packed 12-bit report layouts" src="docs/kiln-qemu/images/report-layouts-light.svg" width="100%">
</picture>

### AMD IOMMU together with a passed-through graphics card (0004)

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/kiln-qemu/images/slot-alias-dark.svg">
  <source media="(prefers-color-scheme: light)" srcset="docs/kiln-qemu/images/slot-alias-light.svg">
  <img alt="Patch 0004: how the two functions of one card use address spaces with x-slot-alias off and on" src="docs/kiln-qemu/images/slot-alias-light.svg" width="100%">
</picture>

- **What it solves.** A graphics card is usually one card with two functions, graphics (function 0)
  and HDMI audio (function 1), in one IOMMU group on the host. VFIO gives a group a single address
  space, while upstream's `amd-iommu` gives every function its own, so with both QEMU does not start
  and reports `group N used in multiple address spaces`.
- **`-device amd-iommu,...,x-slot-alias=on`** makes functions 1 to 7 of the slot below a PCIe port use
  the requester ID of function 0, for DMA and for interrupts, so the whole card shares one address
  space.
- **The guest knows.** The ACPI `IVRS` table lists functions 1 to 7 as aliases of function 0, also for
  functions that are plugged in later, so the guest treats them the same way.
- **Scope.** Only the slot directly below a PCIe root port or switch port. Devices on the root bus
  `pcie.0` do not change, and devices behind a conventional PCI bridge still have the ID of the
  bridge. Devices in different slots that share a host group still cannot be passed through together.
- **Default `off`**: the `IVRS` table and the behaviour are those of upstream. Passed-through devices
  also need upstream's `dma-remap=on`, and `amd-iommu` has to come before them.

### Number of AMD-V address space IDs (0004)

- **`-cpu ...,x-svm-asids=<n>`** sets the number of address space IDs (ASIDs) that the guest reads in
  `EBX` of CPUID `0x8000000A`: how many virtual machines AMD-V can tell apart. Upstream hard-codes
  `16`; real processors differ, see [PARAMETERS.md](docs/kiln-qemu/PARAMETERS.md) for how to read theirs.
- **Only this number changes.** The rest of CPUID stays as it is. A CPU without SVM does not have the
  field, and the option has no effect there.
- **Default `16`**, as upstream; at least `2`, because ASID 0 belongs to the hypervisor itself. QEMU
  rejects a smaller value and does not start.

## Architecture

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/kiln-qemu/images/architecture-dark.svg">
  <source media="(prefers-color-scheme: light)" srcset="docs/kiln-qemu/images/architecture-light.svg">
  <img alt="kiln-qemu architecture: upstream tag, four patches, one per category, one binary, its consumers" src="docs/kiln-qemu/images/architecture-light.svg" width="100%">
</picture>

- **Source.** `upstream-v11.1.4` is a single import commit of QEMU 11.1.4. Each patch in
  `patches/` is one category of changes on top of it; `git am` of all four onto the tag gives the
  same code as the `main` branch (see [Development](#development)).
- **Patches.** One per category: 0001, USB fixes, and 0003, USB input, touch USB passthrough
  (`hw/usb/host-libusb.c`), 0001 also the USB controller (`hw/usb/hcd-xhci.c`); 0002 touches
  hardware identity: SMBIOS, ACPI and PCI IDs (`pci.c`, the x86 machine, NVMe and the HDA codec);
  0004 touches AMD virtualization: the emulated IOMMU and the CPU.
- **Build.** One `qemu-system-x86_64` for `x86_64-softmmu` with KVM, installed under
  `/opt/kiln-qemu/bin/`, with `share/qemu` pointing to the distribution's `/usr/share/qemu`.
- **Consumers.** Kiln launches the binary set in `[qemu] binary` (per VM, else `host.toml`, else
  `kilnd --qemu`). kiln-hardware-profile with `engine = "kiln-qemu"` writes the 0002 options
  into the launch plan, and those of 0004 when its `virtualization` section asks for them;
  with `engine = "stock"` it writes only upstream options. The 0003 sockets
  are for local programs of your own; nothing in the Kiln repositories uses them.

## How it works

### SET_CONFIGURATION in usb-host (0001)

```mermaid
flowchart LR
    A["Guest sends<br/>SET_CONFIGURATION(n)"] --> B{"n != 0 and no<br/>config descriptor n?"}
    B -- "yes" --> S["STALL<br/>interfaces untouched"]
    B -- "no" --> C["free isochronous rings"]
    C --> D["release interfaces<br/>clear configuration, altsetting"]
    D --> E["libusb_set_configuration<br/>(if more than one config)"]
    E --> F["claim interfaces"]
    F --> G["usb_host_ep_update"]
```

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/kiln-qemu/images/usb-replug-dark.svg">
  <source media="(prefers-color-scheme: light)" srcset="docs/kiln-qemu/images/usb-replug-light.svg">
  <img alt="Patch 0001: USB replug sequence before and after v1.1.1" src="docs/kiln-qemu/images/usb-replug-light.svg" width="100%">
</picture>

### When the USB controller sends a sound packet (0001)

```mermaid
flowchart LR
    A["sound packet<br/>with a Frame ID"] --> B{"Frame ID within<br/>the next 895 ms?"}
    B -- "yes" --> W["wait for that<br/>millisecond"]
    B -- "no, it is late" --> L["send it at once"]
    L --> N{"256 packets<br/>in one go?"}
    N -- "no" --> A
    N -- "yes" --> T["go on after 0.125 ms"]
    T --> A
```

### A control command in the input bridge (0003)

```mermaid
flowchart LR
    A["RFC1 datagram"] --> B{"size, magic, version,<br/>sequence, TTL, flags,<br/>issue time valid?"}
    B -- "no" --> R["rejected++"]
    B -- "yes" --> C{"issue time + TTL<br/>already past?"}
    C -- "yes" --> X["expired++"]
    C -- "no" --> P["pending X/Y or<br/>primary button"]
    P --> D{"real report<br/>arrives in time?"}
    D -- "yes" --> M["merged into it<br/>applied++"]
    D -- "no" --> K["cancel IN transfer,<br/>synthetic report<br/>synthetic++"]
    P -- "TTL ends first" --> X
```

## In action

The output below comes from the v1.2.2 binary and the `kiln` CLI; no guest was started.

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/kiln-qemu/images/term-version-dark.svg">
  <source media="(prefers-color-scheme: light)" srcset="docs/kiln-qemu/images/term-version-light.svg">
  <img alt="Terminal: qemu-system-x86_64 --version and kiln host qemu output" src="docs/kiln-qemu/images/term-version-light.svg">
</picture>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/kiln-qemu/images/term-properties-dark.svg">
  <source media="(prefers-color-scheme: light)" srcset="docs/kiln-qemu/images/term-properties-light.svg">
  <img alt="Terminal: -machine q35,help and -device pcie-root-port,help filtered to patch-added properties" src="docs/kiln-qemu/images/term-properties-light.svg">
</picture>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/kiln-qemu/images/term-usb-host-dark.svg">
  <source media="(prefers-color-scheme: light)" srcset="docs/kiln-qemu/images/term-usb-host-light.svg">
  <img alt="Terminal: -device usb-host,help filtered to the input-* properties of patch 0003" src="docs/kiln-qemu/images/term-usb-host-light.svg">
</picture>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/kiln-qemu/images/term-virtualization-dark.svg">
  <source media="(prefers-color-scheme: light)" srcset="docs/kiln-qemu/images/term-virtualization-light.svg">
  <img alt="Terminal: -device amd-iommu,help and -device host-x86_64-cpu,help filtered to the properties of patch 0004" src="docs/kiln-qemu/images/term-virtualization-light.svg">
</picture>

## Requirements

| Item | Needed for | Notes |
| :--- | :--- | :--- |
| Linux x86_64 host with KVM (`/dev/kvm`) | running | The build enables only `x86_64-softmmu` and KVM |
| `/usr/share/qemu` (`qemu-common` on Arch, `qemu-system-data` on Debian/Ubuntu) | running | Keymaps and ROMs; `/opt/kiln-qemu/share/qemu` links to it |
| glib2, pixman, libslirp, libusb, libseccomp, libaio, liburing, libcap-ng, gnutls, zstd, numactl | running and building | Shared libraries for the enabled features |
| meson, ninja, Python 3, a C toolchain, pkg-config, git | building | See [From source](#from-source) |
| [Kiln](https://github.com/kiln-vm/kiln) + [kiln-ovmf](https://github.com/kiln-vm/kiln-ovmf) | recommended | Kiln selects this QEMU with `[qemu] binary`; kiln-ovmf is the matching firmware |

## Installation

### Prebuilt release

Each release carries `kiln-qemu-<version>-linux-x86_64.tar.gz` (a stripped `qemu-system-x86_64`
built with the configure line below), the `.patch` files of that version and `SHA256SUMS.txt`.

```bash
curl -LO https://github.com/kiln-vm/kiln-qemu/releases/download/v1.2.2/kiln-qemu-v1.2.2-linux-x86_64.tar.gz
curl -LO https://github.com/kiln-vm/kiln-qemu/releases/download/v1.2.2/SHA256SUMS.txt
sha256sum --ignore-missing -c SHA256SUMS.txt
mkdir kiln-qemu-v1.2.2 && tar -xzf kiln-qemu-v1.2.2-linux-x86_64.tar.gz -C kiln-qemu-v1.2.2
sudo install -Dm755 "$(find kiln-qemu-v1.2.2 -type f -name qemu-system-x86_64)" \
  /opt/kiln-qemu/bin/qemu-system-x86_64
sudo mkdir -p /opt/kiln-qemu/share && sudo ln -sfn /usr/share/qemu /opt/kiln-qemu/share/qemu
```

### From source

Build dependencies:

```bash
# Arch / CachyOS
sudo pacman -S --needed base-devel ninja meson python git pkgconf \
  glib2 pixman libslirp libusb libseccomp libaio liburing libcap-ng gnutls zstd numactl qemu-common

# Debian / Ubuntu
sudo apt install -y build-essential ninja-build meson pkg-config python3 python3-venv git \
  libglib2.0-dev libpixman-1-dev libslirp-dev libusb-1.0-0-dev libseccomp-dev \
  libaio-dev liburing-dev libcap-ng-dev libgnutls28-dev libzstd-dev libnuma-dev qemu-system-data
```

Configure, build and install (this is the configuration the release binaries use):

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

The version string comes from `git describe`, so a build of the `v1.2.2` tag reports
`11.1.4 (v1.2.2)`. Release binaries are additionally stripped.

### Patches only

To carry the changes into another QEMU 11.1.4 git tree, apply the series with `git am` (it applies
cleanly to `upstream-v11.1.4`, see [Development](#development)):

```bash
git am /path/to/kiln-qemu/patches/*.patch
```

## Quick start

### With Kiln

Point Kiln at the binary in `/etc/kiln/host.toml` (a VM's own `[qemu] binary` wins over this):

```toml
[qemu]
binary = "/opt/kiln-qemu/bin/qemu-system-x86_64"
```

Then check that Kiln can use it:

```bash
kiln host qemu
kiln host qemu /opt/kiln-qemu/bin/qemu-system-x86_64
```

With kiln-hardware-profile, `engine = "kiln-qemu"` (its default) emits the 0002 options; those of
0004 are written only when its `virtualization` section asks for them. See its
[README](https://github.com/kiln-vm/kiln-hardware-profile#readme).

### On a plain command line

The options are ordinary QEMU options. Values below are examples:

```bash
# 0002: machine properties
-machine q35,accel=kvm,x-oem-creator-id=ABCD,x-fwcfg-acpi=off,x-acpi-waet=off,\
x-pci-subvendor-id=0x1234,x-pci-subdevice-id=0x5678

# 0002: SMBIOS chassis, processor and memory
-smbios type=3,chassis-type=3
-smbios type=4,processor-characteristics=auto
-smbios type=16,error-correction=3
-smbios type=17,form_factor=13,mem_type=34

# 0002: per-device IDs
-device pcie-root-port,id=rp1,chassis=1,x-id-subvendor=0x1234,x-id-subdevice=0x5678

# 0003: observer and control bridge on a passed-through device with a packed 12-bit layout
-device usb-host,vendorid=0x1234,productid=0x5678,\
input-report-socket=/run/user/1000/usb-observer.sock,\
input-control-socket=/run/user/1000/usb-control.sock,\
input-control-delta-bits=12,input-control-x-offset=2,input-control-y-offset=3

# 0004: AMD IOMMU, two functions of one card passed through; amd-iommu comes first
-device amd-iommu,dma-remap=on,x-slot-alias=on
-device pcie-root-port,id=rp2,chassis=2
-device vfio-pci,host=0000:01:00.0,bus=rp2,addr=0x0.0,multifunction=on
-device vfio-pci,host=0000:01:00.1,bus=rp2,addr=0x0.1

# 0004: number of AMD-V address space IDs
-cpu host,x-svm-asids=32768
```

List what the binary accepts with `-machine q35,help`, `-device <name>,help` (see
[In action](#in-action)).

## Reference

The full parameter list, in Chinese, is [docs/kiln-qemu/PARAMETERS.md](docs/kiln-qemu/PARAMETERS.md).

### SMBIOS (0002)

| Option | Values | Unset |
| :--- | :--- | :--- |
| `-smbios type=3,chassis-type=` | SMBIOS chassis type, e.g. `3`, `7`, `9`, `10` | `0x01` Other |
| `-smbios type=4,processor-characteristics=` | `auto`: from the guest CPU | `0x02` Unknown |
| `-smbios type=4,processor-64bit=` | `on` / `off`, bit `0x04` | as the option above |
| `-smbios type=4,processor-multi-core=` | `on` / `off`, bit `0x08` | as the option above |
| `-smbios type=4,processor-hw-thread=` | `on` / `off`, bit `0x10` | as the option above |
| `-smbios type=4,processor-nx=` | `on` / `off`, bit `0x20` | as the option above |
| `-smbios type=4,processor-virt=` | `on` / `off`, bit `0x40` | as the option above |
| `-smbios type=4,processor-power-control=` | `on` / `off`, bit `0x80` | not set |
| `-smbios type=16,error-correction=` | `1`–`7`, e.g. `3` none, `5` single-bit ECC | `0x06` multi-bit ECC |
| `-smbios type=17,form_factor=` | e.g. `9` DIMM, `13` SODIMM | `0x09` DIMM |
| `-smbios type=17,mem_type=` | e.g. `24` DDR3, `26` DDR4, `34` DDR5 | `0x07` RAM |
| `-smbios type=17,total_width=`, `data_width=` | width in bits | unknown; `64` with `mem_type` |
| `-smbios type=17,type_detail=` | type detail bits, e.g. `0x80` Synchronous | `0x02` Other; `0x80` with `mem_type` |

### Machine (0002)

| Property | Type | Default | Effect |
| :--- | :--- | :--- | :--- |
| `x-oem-creator-id` | string, ≤ 4 bytes | `BXPC` | Creator ID of every ACPI table header |
| `x-fwcfg-acpi` | bool | `on` | `off` omits `QEMU0002` from the DSDT |
| `x-acpi-waet` | bool | `on` | `off` does not build `WAET` |
| `x-pci-subvendor-id` | uint16 | `0x1AF4` | Default subsystem vendor ID; `0` keeps it |
| `x-pci-subdevice-id` | uint16 | `0x1100` | Default subsystem ID; `0` keeps it |

### PCI device (0002)

| Property | Type | Default | Writes |
| :--- | :--- | :--- | :--- |
| `x-id-vendor` | uint16 | `0` (keep) | Vendor ID `0x00` |
| `x-id-device` | uint16 | `0` (keep) | Device ID `0x02` |
| `x-id-subvendor` | uint16 | `0` (keep) | `0x2C` (Type 0) or SSVID `+4` (Type 1) |
| `x-id-subdevice` | uint16 | `0` (keep) | `0x2E` (Type 0) or SSVID `+6` (Type 1) |

`hda-output`, `hda-duplex` and `hda-micro` have the same four options for the upper and lower 16 bits
of the codec ID and the subsystem ID.

### usb-host (0003, Linux)

| Property | Type | Default | Meaning |
| :--- | :--- | :--- | :--- |
| `input-report-socket` | path | unset (off) | `SOCK_STREAM` observer socket |
| `input-report-endpoint` | uint8 | `0` (all) | Only frames from this IN endpoint (`0x81`–`0x8f`) |
| `input-control-socket` | path | unset (off) | `SOCK_DGRAM` control socket |
| `input-control-endpoint` | uint8 | `0x81` (129) | IN endpoint whose reports are modified (`0x81`–`0x8f`) |
| `input-control-report-length` | uint8 | `8` | Report length in bytes, 1–64 |
| `input-control-delta-bits` | uint8 | `16` | `8`, `16` (little-endian), or `12` (packed) |
| `input-control-x-offset` | uint8 | `2` | Byte offset of X |
| `input-control-y-offset` | uint8 | `4` | Byte offset of Y; must be X + 1 when packed |
| `input-control-wheel-offset` | uint8 | `1` | Wheel byte, zeroed in synthetic reports; `255` = none |
| `input-control-buttons-offset` | uint8 | `0` | Buttons byte |
| `input-control-primary-mask` | uint8 | `1` | Bit(s) of the primary button, non-zero |
| `input-control-max-step` | uint16 | `32` | Most motion added per axis per report, 1–1024 |

Read-only once the device has started, read with `qom-get`; do not set them at startup:
`input-control-pending-x`, `-pending-y`, `-last-sequence`, `-received`, `-applied`, `-rejected`,
`-expired`, `-synthetic`, `-wake-failures`.

### AMD virtualization (0004)

| Option | Type | Default | Effect |
| :--- | :--- | :--- | :--- |
| `-device amd-iommu,x-slot-alias=` | bool | `off` | `on`: functions 1 to 7 of the slot below a PCIe port use the requester ID of function 0, also in the `IVRS` table |
| `-cpu …,x-svm-asids=` | uint32, ≥ 2 | `16` | `EBX` of CPUID `0x8000000A`, the number of ASIDs; only on a CPU with SVM |

### Wire formats (0003)

Connection rules and example clients: [docs/kiln-qemu/INPUT-SOCKETS.md](docs/kiln-qemu/INPUT-SOCKETS.md)
(in Chinese).

All fields are little-endian. Times are nanoseconds of QEMU's `QEMU_CLOCK_REALTIME`, which is
`CLOCK_MONOTONIC` on Linux.

Observer frame, 96 bytes:

| Offset | Field | Type | Value |
| :--- | :--- | :--- | :--- |
| 0 | magic | u32 | `RFI1` (`0x31494652`) |
| 4 | version | u16 | `1` |
| 6 | header_size | u16 | `32` |
| 8 | timestamp_ns | u64 | when the report was copied out |
| 16 | sequence | u64 | counts every report, sent or dropped |
| 24 | vendor_id, product_id | u16, u16 | from the device descriptor |
| 28 | bus_num, device_addr | u8, u8 | host bus and address |
| 30 | endpoint | u8 | IN endpoint, e.g. `0x81` |
| 31 | length | u8 | valid bytes in `data`, ≤ 64 |
| 32 | data | 64 bytes | the report as the guest sees it, zero padded |

Control command, 32 bytes:

| Offset | Field | Type | Rule |
| :--- | :--- | :--- | :--- |
| 0 | magic | u32 | `RFC1` (`0x31434652`) |
| 4 | version | u16 | `2` |
| 6 | command_size | u16 | `32` |
| 8 | sequence | u64 | non-zero, greater than the last accepted |
| 16 | delta_x, delta_y | i16, i16 | only with flag `0x0001`, else `0` |
| 20 | ttl_ms | u16 | 1–500 |
| 22 | flags | u16 | exactly one of `0x0001` apply motion, `0x0002` primary down, `0x0004` primary up |
| 24 | issued_at_ns | u64 | non-zero, at most 5 ms ahead of QEMU's clock |

## Ecosystem

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/kiln-qemu/images/ecosystem-dark.svg">
  <source media="(prefers-color-scheme: light)" srcset="docs/kiln-qemu/images/ecosystem-light.svg">
  <img alt="The Kiln ecosystem" src="docs/kiln-qemu/images/ecosystem-light.svg" width="100%">
</picture>

| Repository | Role | Latest | Language |
| :--- | :--- | :--- | :--- |
| [kiln](https://github.com/kiln-vm/kiln) | Orchestrator: `kilnd` daemon + `kiln` CLI | v0.11.0 | Rust |
| [kiln-qemu](https://github.com/kiln-vm/kiln-qemu) | QEMU 11.1.4 + patches by category | v1.2.2 | C |
| [kiln-ovmf](https://github.com/kiln-vm/kiln-ovmf) | Dynamic OEM UEFI firmware (edk2-stable202611) | v1.1.1 | EDK II / Python |
| [kiln-hardware-profile](https://github.com/kiln-vm/kiln-hardware-profile) | Plan v2 plugin: coherent OEM hardware identity | v1.5.0 | Python |
| [kiln-vm-check](https://github.com/kiln-vm/kiln-vm-check) | Windows guest identity & consistency inspector | v1.2.0 | Go |

## Documentation

- [docs/kiln-qemu/PARAMETERS.md](docs/kiln-qemu/PARAMETERS.md): every added option (in Chinese).
- [docs/kiln-qemu/INPUT-SOCKETS.md](docs/kiln-qemu/INPUT-SOCKETS.md): how to connect to the input observer and control sockets (in Chinese).
- [docs/kiln-qemu/CHANGELOG.md](docs/kiln-qemu/CHANGELOG.md): what changed in each version (in Chinese).
- [patches/](patches/): the four patches with their commit messages.
- [README.rst](README.rst) and [docs/](docs/): upstream QEMU's own documentation.
- [Releases](https://github.com/kiln-vm/kiln-qemu/releases): binaries, patches and checksums per version.

## Development

### Patch categories

| Category | Patch | What belongs here | Section in kiln-hardware-profile |
| :--- | :--- | :--- | :--- |
| USB fixes | 0001 | Bugs in the USB part of upstream. The only category that may be always active, without an option | none |
| Hardware identity | 0002 | Models, IDs and firmware tables that the guest reads: SMBIOS, ACPI, PCI / HDA | `smbios`, `acpi`, `pci`, `disks` |
| USB input | 0003 | Input reports of passed-through USB devices | none |
| AMD virtualization | 0004 | AMD features for running virtual machines inside the guest: IOMMU, CPU | `virtualization` |

Up to v1.2.0 there were seven patches; the [changelog](docs/kiln-qemu/CHANGELOG.md) lists the old and
the new numbers.

When something new is added:

1. One category, one patch: it goes into the patch of its category. Only if none of the four fits, it
   becomes a new category and a new patch with the next number. Existing numbers never change.
2. Except for the USB fixes, everything has its own option, and without it nothing differs from upstream.
3. What can be tested automatically comes with a test in `tests/qtest/`, as 0001 and 0004 do.
4. It is described in the matching section of [PARAMETERS.md](docs/kiln-qemu/PARAMETERS.md) and in the
   changelog. If the plugin has to fill in the value, the matching section of the plugin gets a
   switch that is off by default.

The four patches do not depend on each other: every one applies to the upstream tag on its own.

### Maintaining the series

The series is maintained as one commit per category on top of the upstream tag; follow-up changes
are folded into the patch they belong to. On `main` every change is still a commit of its own:

- 0001: `fbcc2ece6`, `e4aeac842`, `87ab5a669`
- 0002: SMBIOS `65fe9aebd`, `ce520b147`, `cdbf5f33e`; ACPI `29bae7377`; PCI / HDA `fb0e93718`, `6aa0428f3`
- 0003: `d5a8ab524`, `7908fdaa6`, `81ca850a2`, `2ecb152af`
- 0004: IOMMU `090bd633c`; CPU `c90a1af44`

`9383ea27b` only tidies the code style; its parts are in 0002 and 0003.

```mermaid
flowchart LR
    A["Import new upstream<br/>tag upstream-vX"] --> B["git am patches/*.patch<br/>resolve conflicts"]
    B --> C["build and test<br/>configure + ninja"]
    C --> D["fold changes per category<br/>git format-patch"]
    D --> E["git am onto a clean tag<br/>diff against main"]
    E --> F["tag, release binary,<br/>patches, SHA256SUMS"]
```

Upstream's `.gitignore` ignores `*.patch`, so a new patch file has to be added with
`git add -f patches/`.

Check that the exported series reproduces the source on `main` (from the repository root):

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
  <img alt="Terminal: git am of patches 0001 to 0004 onto upstream-v11.1.4 reproduces the source on main" src="docs/kiln-qemu/images/term-series-check-light.svg">
</picture>

## Project layout

Only the parts that differ from upstream QEMU:

```text
kiln-qemu/
├── patches/                     # 0001–0004, git format-patch against upstream-v11.1.4
├── docs/kiln-qemu/
│   ├── PARAMETERS.md            # option reference (Chinese)
│   ├── INPUT-SOCKETS.md         # input observer and control sockets (Chinese)
│   ├── CHANGELOG.md             # release notes (Chinese)
│   └── images/                  # README pictures (light/dark SVG)
├── hw/usb/host-libusb.c         # 0001, 0003
├── hw/usb/hcd-xhci.c            # 0001
├── hw/smbios/smbios.c           # 0002
├── hw/acpi/aml-build.c          # 0002
├── hw/i386/acpi-build.c         # 0002, 0004
├── hw/i386/amd_iommu.c          # 0004
├── hw/i386/fw_cfg.c             # 0002
├── hw/i386/x86.c                # 0002
├── hw/pci/pci.c                 # 0002
├── hw/nvme/ctrl.c               # 0002
├── hw/audio/hda-codec.c         # 0002
├── target/i386/cpu.c            # 0004
├── tests/qtest/                 # tests of 0001: usb-hcd-xhci-test.c; of 0004: amd-iommu-test.c, test-x86-cpuid-compat.c
├── include/hw/…                 # headers of 0002
├── qemu-options.hx              # 0002, 0004
├── README.md                    # this file
└── README.zh-CN.md              # Chinese version
```

## License

QEMU as a whole is released under the GNU General Public License, version 2; individual files
carry their own compatible licences. See [LICENSE](LICENSE), [COPYING](COPYING) and
[COPYING.LIB](COPYING.LIB). The patches are distributed under the same terms.
