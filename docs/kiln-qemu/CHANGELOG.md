# kiln-qemu 更新日志

## [v1.2.2] - 2026-12-29

修复 USB 耳机、麦克风偶尔断声 2 秒。并入 `0001`（USB 修复），重新导出 `patches/0001`，文件名和标题随之改变；`0002`–`0004` 不变，没有新参数：

- **原因**：USB 的声音每毫秒发一个包，Windows 给每个包写上该在哪一毫秒发出，这个编号（帧号）2048 毫秒转一圈。迟到超过 32 毫秒的包，上游的 USB 控制器当成下一圈的，再等一圈才发。虚拟机或 QEMU 只停住一下，声音就断 2 秒；编号刚转完一圈时，迟到 1 毫秒也会这样。
- **0001（`87ab5a669`）**：迟到的包立即发送。xHCI 规范 §4.11.2.5 规定最多只能提前 895 毫秒排包，超出这个范围的编号只可能已经过去。没到时间的包照旧等到时间再发。
- **0001**：迟到的包超过 256 个时，剩下的在下一个 0.125 毫秒接着处理，不用等客户机再通知一次；客户机停用端点时一起取消。
- **自动测试**：`usb-hcd-xhci-test` 新增两项，检查提前、准时、迟到的包各在什么时候发出，以及 300 个迟到的包能否全部发完。
- 对 `qemu-xhci`、`nec-usb-xhci` 上的所有 USB 设备生效。停住的那一段仍然没有声音，去掉的是多等的 2 秒。

在自动测试里模拟放音时停住 136 毫秒：v1.2.1 静音 2048 毫秒，v1.2.2 静音 107 毫秒。尚未在 Windows 客户机里用真实耳机验证。

## [v1.2.1] - 2026-12-29

补丁从 7 个合成 4 个，一类一个。**源码、参数和行为与 v1.2.0 完全相同**，已经装了 v1.2.0 的不用重新安装。

| 类别 | 现在的编号 | v1.2.0 及以前的编号 |
| :--- | :--- | :--- |
| USB 修复 | 0001 | 0001 |
| 硬件信息 | 0002 | 0002 SMBIOS、0003 ACPI、0004 PCI / HDA |
| USB 输入 | 0003 | 0005 |
| AMD 虚拟化 | 0004 | 0006 AMD IOMMU、0007 x86 CPU |

- 四个补丁打出来的源码和原来七个打出来的逐字相同。0001 没有变，0003 只换了编号。
- 四个补丁互不依赖，每个都能单独打到 `upstream-v11.1.4` 上。之前 0004 必须先打 0003。
- 归类规则改为按类别：新内容并进所属类别的补丁，四类都不合适才新开一个。
- 本文件里 v1.2.0 及更早的各节写的都是旧编号。

## [v1.2.0] - 2026-12-29

新增一类补丁“AMD 虚拟化”，两个补丁各管一个子系统，都默认关闭；不写参数时和 v1.1.4 一样：

- **0006（AMD IOMMU，`090bd633c`）**：`amd-iommu` 新增 `x-slot-alias`。打开后，PCIe 端口下面同一插槽的几个功能共用功能 0 的地址空间和中断设置，并写进 `IVRS` 表。之前，画面和声音同属一个 IOMMU 组的显卡不能和 `amd-iommu` 一起直通，QEMU 报 `group N used in multiple address spaces`。
- **0007（x86 CPU，`c90a1af44`）**：新增 `x-svm-asids`，设置客户机看到的 ASID 数量（CPUID `0x8000000A` 的 `EBX`），默认仍是上游的 `16`。
- **自动测试**：`amd-iommu-test` 检查 `x-slot-alias` 开和关时的内存读写、中断和 `IVRS` 表；`test-x86-cpuid-compat` 检查 `x-svm-asids` 的默认值和设定值。
- **0003、0004、0005（并入 `9383ea27b`）**：只整理代码格式，功能、参数和报文不变；0003 的标题去掉多余的“3/4”。
- [INPUT-SOCKETS.md](INPUT-SOCKETS.md) 的计数器表补上 `input-control-wake-failures` 和每一项的判断方法。
- README 新增补丁分类和新内容归类的规则；补丁集的核对改为和 `main` 比较。

尚未在客户机里和真实显卡一起测试。

## [v1.1.4] - 2026-12-28

`0002`、`0004` 里写死的值都改成参数，重新导出 `patches/0002`（并入 `cdbf5f33e`）与 `patches/0004`（并入 `6aa0428f3`）。从这一版起，除 `0001` 修正的 USB 错误外，不写参数就和原版 QEMU 11.1.4 一样：

- **0002（SMBIOS Type 4）**：处理器特征改为可选。`processor-characteristics=auto` 按客户机 CPU 填写，`processor-64bit`、`-multi-core`、`-hw-thread`、`-nx`、`-virt`、`-power-control` 逐项设置。**v1.1.3 不写参数也会自动填写，升级后要写 `auto` 才有同样的值**；kiln-hardware-profile 的预设会写上。
- **0002（SMBIOS Type 16）**：新增 `error-correction`，设置内存纠错类型，默认仍是上游的 `6`（多比特 ECC）。
- **0002（SMBIOS Type 17）**：新增 `total_width`、`data_width`、`type_detail`。之前写了 `mem_type`，这三项就固定为 64 位和 `0x80`，不能单独改。
- **0002**：`chassis-type`、`form_factor`、`mem_type` 超出 1–255 时报错。之前会悄悄变成另一个值，例如 `chassis-type=300` 变成 `44`。
- **0002**：`-help` 补上本补丁新增的全部 `-smbios` 参数。
- **0004（HDA）**：编解码器厂商 ID 恢复为上游的 `0x1af4`，不再写死成 `0x10ec`；`hda-output`、`hda-duplex`、`hda-micro` 新增 `x-id-vendor`、`x-id-device`、`x-id-subvendor`、`x-id-subdevice`。
- **0004（NVMe）**：只写 `x-id-vendor` 或 `x-id-device` 其中一个时，另一个保持原来的值。之前会变成 `0x0000`。

## [v1.1.3] - 2026-12-28

`0002` 增加处理器特征，重新导出 `patches/0002`（合并 `65fe9aebd` 与 `ce520b147`），没有新增参数：

- **SMBIOS Type 4**：x86 机器的处理器特征按客户机的 CPU 型号和拓扑填写（64 位、多核、多线程、执行保护、虚拟化扩展），有的才置位。之前沿用上游的固定值 `0x02`（Unknown），与客户机从 CPUID 读到的不一致。
- [INPUT-SOCKETS.md](INPUT-SOCKETS.md) 补充 ATK 8K 与罗技 Lightspeed 接收器的报告布局。

## [v1.1.2] - 2026-12-28

修复 `0005` 的稳定性问题，重新导出 `patches/0005`（合并 `2ecb152af`），帧格式和参数不变：

- **观测**：客户端读得慢、缓冲区写满时只丢弃该帧，不再断开连接；发送缓冲区加大到 1 MB。
- **观测**：连接和断开由主循环即时处理，不再等下一份报告；客户端离开后，排队的下一个马上接上，不再错过报告。
- **观测**：套接字权限改为 `0666`，与控制套接字一致。之前由 umask 决定，Kiln 以 `kiln-qemu` 用户启动 QEMU 时，普通用户连不上。
- **控制**：主键的存活时间到期后，设备静止时也会抬起。之前要等鼠标下一次移动。
- **控制**：超过 `input-control-max-step` 的位移，设备静止时也会连续发完。之前补发的调用误放在 `usb_host_handle_control()`，只会发出第一份；现在放在 `usb_host_handle_data()`。
- 新增 [INPUT-SOCKETS.md](INPUT-SOCKETS.md) 对接说明。

## [v1.1.1] - 2026-12-23

修复 `0001` 引入的 USB 拔插问题，重新导出 `patches/0001`（合并 `fbcc2ece6` 与 `e4aeac842`）；`patches/0005` 随 `host-libusb.c` 底稿变化重新导出，内容不变：

- **0001（USB 2.0 合规）**：去掉「配置号与当前相同就直接返回成功」的短路。它依据的 `udev->configuration` 在设备拔出后没有清零，设备插回后客户机发出 `SET_CONFIGURATION(1)` 时被短路，接口一直没有重新占用，随后的 `SET_INTERFACE` 报 `LIBUSB_ERROR_NOT_FOUND`，USB 麦克风等音频设备在客户机里用不了。现在合法的 `SET_CONFIGURATION`（包括配置号不变）照上游重新占用接口，并像 `SET_INTERFACE` 一样先释放旧端点的等时传输；非法配置号仍按 USB 2.0 §9.4.7 返回 `STALL`，不释放接口。
- **0001**：`usb_host_release_interfaces()` 同时清零 `configuration`、`ninterfaces` 和 `altsetting[]`，与 `usb_host_claim_interfaces()` 的设置成对，避免设备重新打开时旧的备用设置号触发 `usb_host_ep_update()` 的断言。
- **0001**：`SET_CONFIGURATION` 不再同步调用 `usb_host_abort_xfers()`：释放接口时内核已经结束这些接口上的传输，同步等待最长会让主循环停 250 ms。

## [v1.1.0] - 2026-12-21

在 `v1.0.0` 4 补丁基线上新增第 5 个子系统补丁（提交 `d5a8ab524` / `7908fdaa6` / `81ca850a2`）：

- **0005（USB 透传输入观测与控制桥接）**：`usb-host` 新增基于 Linux `AF_UNIX SOCK_STREAM` 的输入报告观测服务端（`input-report-socket`）与基于 `AF_UNIX SOCK_DGRAM` 的输入控制桥接（`input-control-socket`），支持 8/12/16-bit 有符号 X/Y 位移（含高回报率鼠标接收器紧凑 12-bit 共享中间字节布局）。
- 导出 `patches/0005` 合并补丁文件并更新 `README.md` 与 `PARAMETERS.md` 文档。

## [v1.0.0] - 2026-12-21

基于上游 `QEMU v11.1.4` 建立纯净、按子系统整理的 4 补丁基线，全面配套 `kiln v0.9.1` 与 `kiln-hardware-profile v1.1.0`：

- **0001（USB 2.0 合规）**：`usb-host` 对非法 `SET_CONFIGURATION` 返回 `STALL`（USB 2.0 §9.4.7）。
- **0002（SMBIOS）**：合并 Type 3 `chassis-type` 与 Type 17 `form_factor` / `mem_type`（`DDR5` / `SODIMM`）。
- **0003（ACPI）**：合并 `x-oem-creator-id`、`x-fwcfg-acpi` 与 `x-acpi-waet`。
- **0004（PCI / HDA）**：合并单设备 `x-id-*`、Type 1 PCIe 桥 `PCI_CAP_ID_SSVID` 覆写（清零 `0x1B36`）、Q35 全局 `x-pci-subvendor-id / subdevice-id` 及 Realtek HDA。
- 导出 `patches/0001`–`0004` 标准补丁文件并提供参数文档。
