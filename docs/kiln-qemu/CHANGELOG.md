# kiln-qemu 更新日志

## [v1.0.0] - 2026-12-21

基于上游 `QEMU v11.1.4` 建立纯净、按子系统整理的 4 补丁基线，全面配套 `kiln v0.9.1` 与 `kiln-hardware-profile v1.1.0`：

- **0001（USB 2.0 合规）**：`usb-host` 对非法 `SET_CONFIGURATION` 返回 `STALL`（USB 2.0 §9.4.7）。
- **0002（SMBIOS）**：合并 Type 3 `chassis-type` 与 Type 17 `form_factor` / `mem_type`（`DDR5` / `SODIMM`）。
- **0003（ACPI）**：合并 `x-oem-creator-id`、`x-fwcfg-acpi` 与 `x-acpi-waet`。
- **0004（PCI / HDA）**：合并单设备 `x-id-*`、Type 1 PCIe 桥 `PCI_CAP_ID_SSVID` 覆写（清零 `0x1B36`）、Q35 全局 `x-pci-subvendor-id / subdevice-id` 及 Realtek HDA。
- 导出 `patches/0001`–`0004` 标准补丁文件并提供参数文档。
