# 输入观测与控制：对接说明

写给要对接补丁 0003 的程序作者。它在直通的 USB 鼠标上提供两个本机接口，只在 Linux 上可用，不走网络，默认关闭：

| | 观测 | 控制 |
| :--- | :--- | :--- |
| 用途 | 读取客户机收到的每一份输入报告 | 给鼠标报告叠加位移、按下或抬起主键 |
| 参数 | `input-report-socket` | `input-control-socket` |
| 套接字 | `AF_UNIX` `SOCK_STREAM` | `AF_UNIX` `SOCK_DGRAM` |
| 服务端 | QEMU 监听，客户端连接 | QEMU 绑定，客户端直接发送 |
| 消息 | 固定 96 字节一帧 | 固定 32 字节一条 |
| 回应 | 只发不收，客户端发来的内容会被丢弃 | 只收不回，没有应答 |
| 同时使用 | 一个客户端，其余排队 | 可以多个，共用一套序号 |

所有整数都是小端。所有时间都是 `CLOCK_MONOTONIC` 的纳秒数，不是日期时间。

## 1. 打开接口

**先准备目录。** Kiln 启动的 QEMU 以 `kiln-qemu` 用户运行，目录要让它能写。`/run` 重启后会清空，所以写成
`/etc/tmpfiles.d/kiln-input.conf`，每次开机自动创建：

```
d /run/kiln-input 0750 kiln-qemu kiln -
```

不想重启就立即创建一次：

```bash
sudo systemd-tmpfiles --create /etc/tmpfiles.d/kiln-input.conf
```

**再给鼠标加参数。** 用 `kiln plan <虚拟机> --json` 找到鼠标那条 `usb-host` 参数的 ID（下面以 `usb2` 为例），写进虚拟机配置，
重新启动虚拟机生效：

```toml
[[qemu.arg]]
id = "usb2"

[qemu.arg.set]
input-report-socket = "/run/kiln-input/report.sock"
input-report-endpoint = "0x81"
input-control-socket = "/run/kiln-input/control.sock"
input-control-endpoint = "0x81"
input-control-report-length = "8"
input-control-delta-bits = "16"
input-control-x-offset = "2"
input-control-y-offset = "4"
```

端点、长度、位宽和偏移必须按鼠标的实际格式填写，见[第 4 节](#4-确定鼠标的报告布局)。只用观测时，不需要写 `input-control-*`。

**偶尔才开**，就在 `id = "usb2"` 旁边加一行 `with = "input"`（Kiln v0.10.0 起）。平时启动不会打开接口，加 `--with input` 才带上：

```bash
kiln vm start <虚拟机> --with input
```

**只想开这一次**，就不改配置，启动时用 `--edit` 带上同样的参数，写成一行。下次正常启动时接口不会打开：

```bash
kiln vm start <虚拟机> --edit '{ id = "usb2", set = { input-report-socket = "/run/kiln-input/report.sock", input-report-endpoint = "0x81" } }'
```

**看接口开没开。** QEMU 把结果写在这次启动的日志里：

```bash
kiln vm logs <虚拟机> latest | grep -o 'usb-host input .*'
```

| 输出 | 意思 |
| :--- | :--- |
| `usb-host input observer listening on …` | 观测接口已打开 |
| `usb-host input control enabled: …` | 控制接口已打开 |
| 以 `Permission denied` 结尾 | `kiln-qemu` 用户不能在这个目录里建文件，接口没有打开，鼠标照常使用。换成上面准备的目录 |
| 没有输出 | 启动时没有带上参数 |

## 2. 观测

连接后持续接收，每完成一次中断 IN 传输就有一帧，共 96 字节：

| 偏移 | 字段 | 类型 | 值 |
| :--- | :--- | :--- | :--- |
| 0 | magic | u32 | `RFI1`（`0x31494652`） |
| 4 | version | u16 | `1` |
| 6 | header_size | u16 | `32` |
| 8 | timestamp_ns | u64 | 报告复制出去的时刻 |
| 16 | sequence | u64 | 每份报告加 1，无论发出还是丢弃 |
| 24 | vendor_id、product_id | u16、u16 | 取自设备描述符 |
| 28 | bus_num、device_addr | u8、u8 | 宿主机总线与地址 |
| 30 | endpoint | u8 | IN 端点，如 `0x81` |
| 31 | length | u8 | `data` 中有效字节数，≤ 64 |
| 32 | data | 64 字节 | 客户机看到的报告（含叠加的位移和按键），不足补零 |

客户端要做到：

- **按 96 字节切分。** 一次 `recv` 可能收到多帧，也可能收到半帧，剩余字节留到下次。
- **检查 magic、version、header_size**，不符就断开。
- **用 sequence 判断丢帧。** 发送从不等待：客户端读得慢、缓冲区满时，丢掉新的帧，连接保留。缓冲区申请 1 MB
  （受 `net.core.wmem_max` 限制），8000 Hz 下约能容纳 0.3 秒。
- **单独用一个线程读**，一次多读几帧，再交给别的线程处理。
- **不要关闭写方向**（`shutdown(SHUT_WR)`），QEMU 会当作客户端离开。

## 3. 控制

每条指令是一个数据报，32 字节：

| 偏移 | 字段 | 类型 | 规则 |
| :--- | :--- | :--- | :--- |
| 0 | magic | u32 | `RFC1`（`0x31434652`） |
| 4 | version | u16 | `2` |
| 6 | command_size | u16 | `32` |
| 8 | sequence | u64 | 非零，且大于上一条被接受的序号 |
| 16 | delta_x、delta_y | i16、i16 | 只在 flags 为 `0x0001` 时可以非零 |
| 20 | ttl_ms | u16 | 1–500 |
| 22 | flags | u16 | 恰好一个：`0x0001` 叠加位移、`0x0002` 主键按下、`0x0004` 主键抬起 |
| 24 | issued_at_ns | u64 | 非零，最多比 QEMU 的时钟超前 5 ms |

- **序号用 `CLOCK_MONOTONIC` 纳秒值。** QEMU 一直记着上次的序号；从 1 开始计数的程序，重启后发的指令会全部被拒绝。
- **位移会累加。** 没用完的位移合计限制在 ±4096，每份报告每个轴最多叠加 `input-control-max-step`（默认 32），
  分多份报告发完。鼠标静止时由 QEMU 合成报告，不用等鼠标移动。
- **按键不等位移。** 按下和抬起从下一份报告起立即生效，不会等前面的位移发完。要先移动再点击，中间留一点时间。
- **过期作废。** 从 `issued_at_ns` 起超过 `ttl_ms`，没用完的位移会丢弃。几条指令的位移累加在一起时，以最早到期的为准。
- **按下会自动抬起。** 收到抬起指令，或存活时间到期，主键就抬起，客户端崩溃也不会一直按着。要长按就在到期前重复发送按下指令。

## 4. 确定鼠标的报告布局

- **端点**：`lsusb -v -d <厂商>:<产品>` 中鼠标接口的 `bEndpointAddress`，如 `0x83`。
- **长度、位宽、偏移**：看鼠标接口的 HID 报告描述符。偏移从报告的第 0 字节算起；报告带 Report ID 时，ID 占第 0 字节。

| `input-control-delta-bits` | X、Y 的存放方式 | 偏移要求 |
| :--- | :--- | :--- |
| `8` | 各 1 字节，有符号 | 不重叠 |
| `12` | 共 3 字节：X 低 8 位；Y 低 4 位与 X 高 4 位；Y 高 8 位 | Y = X + 1 |
| `16` | 各 2 字节，小端，有符号 | 不重叠 |

例：12 位布局下 X = 5、Y = −3，三个字节是 `05 D0 FF`。

偏移重叠或超出报告长度时，QEMU 打印警告并关闭控制接口，鼠标照常使用。**位宽或偏移填错但没有越界时检查不出来**，
客户机里的鼠标会乱跳。

默认值只是占位，不对应某一只鼠标，使用控制接口时要逐项填写。下面两只的数据读自实物的报告描述符。
ATK 在 Windows 11 客户机里实测过观测和位移，按下、抬起还没有测；罗技还没有用控制接口实测：

| 参数 | 默认值 | ATK 8K 接收器（`373b:101b`） | 罗技 Lightspeed 接收器（`046d:c539`，G Pro） |
| :--- | :--- | :--- | :--- |
| `input-control-endpoint` | `0x81` | `0x83` | `0x82` |
| `input-control-report-length` | `8` | `7` | `9` |
| `input-control-delta-bits` | `16` | `16` | `16` |
| `input-control-buttons-offset` | `0` | `0` | `1` |
| `input-control-x-offset` | `2` | `1` | `3` |
| `input-control-y-offset` | `4` | `3` | `5` |
| `input-control-wheel-offset` | `1` | `5` | `7` |
| Report ID | — | 无 | `2` |

- **一个接收器可能有多个鼠标端点。** ATK 的 `0x82` 也声明了鼠标报告，格式不同；`0x83` 的轮询间隔是 0.125 ms，`0x82` 是 1 ms。
  先用观测接口（`input-report-endpoint` 设为 `0`）移动鼠标，看报告来自哪个端点；换过回报率后再看一次。
- **带 Report ID 的鼠标，启动后要先动一下。** QEMU 用最近一份真实报告作模板合成报告；还没有收到过报告时模板全为零，
  Report ID 也是零，客户机会忽略。

## 5. 连接、断开与权限

| 情况 | 表现 | 客户端怎么做 |
| :--- | :--- | :--- |
| 虚拟机没启动，或启动时没带参数 | 文件不存在；或上次留下的旧文件，连接报 `ECONNREFUSED` | 隔一会儿重试 |
| 虚拟机重启 | 观测连接断开，套接字重新创建 | 重新连接 |
| 已有观测客户端 | 能连上，但收不到数据，前一个断开后才轮到 | 等待 |
| 没有权限 | `EACCES` | 见下 |

两个套接字的权限都是 `0666`，谁能使用由所在目录的权限决定。观测能看到这个设备的全部输入，控制能操作鼠标，
所以目录只给需要的用户：[第 1 节](#1-打开接口)的写法只允许 `kiln-qemu` 用户、`kiln` 组成员和 root 进入。

## 6. 排查

控制接口不回应错误，用计数器判断。它们是 `usb-host` 设备的 QOM 属性，用 QMP `qom-get` 读取，路径为
`/machine/peripheral/<设备 ID>`：

| 属性 | 含义 | 怎么看 |
| :--- | :--- | :--- |
| `input-control-received` | 收到的数据报 | 不涨：指令没有送到 |
| `input-control-rejected` | 被拒绝：长度、magic、版本、序号、存活时间、flags 或发出时间不合法 | 在涨：对照[第 3 节](#3-控制)的规则检查，最常见的是重启后又从 1 开始编号 |
| `input-control-expired` | 到期作废，或主键到期抬起 | 在涨：指令到得太晚，或位移没来得及用完 |
| `input-control-applied` | 发生了叠加的报告 | 在涨：控制在生效 |
| `input-control-synthetic` | 其中由 QEMU 合成的报告 | 鼠标静止时会涨，属于正常 |
| `input-control-wake-failures` | 要合成报告时，取消等待中的 IN 传输失败 | 通常为 `0` |
| `input-control-pending-x`、`-pending-y` | 还没用完的位移 | 用完回到 `0`；停在别的值：端点填错，或客户机没有在读取鼠标 |
| `input-control-last-sequence` | 上一条被接受的序号 | 新指令的序号必须比它大 |

虚拟机启动后，这些属性只能读，不能改。不要把它们写进启动参数：`input-control-last-sequence` 写大了，序号不比它大的指令都会被拒绝。

Kiln 自己占用虚拟机的 QMP 连接，也不显示这些计数；需要看时，单独启动 QEMU 调试。

## 7. 示例（Python）

观测，断开后自动重连：

```python
import socket, struct, sys, time

HEADER = struct.Struct("<4sHHQQHHBBBB")
FRAME = 96

def observe(path):
    last = None
    with socket.socket(socket.AF_UNIX, socket.SOCK_STREAM) as s:
        s.connect(path)
        buf = b""
        while chunk := s.recv(65536):
            buf += chunk
            while len(buf) >= FRAME:
                frame, buf = buf[:FRAME], buf[FRAME:]
                magic, version, size, t, seq, vid, pid, bus, addr, ep, n = HEADER.unpack_from(frame)
                if (magic, version, size) != (b"RFI1", 1, 32):
                    raise ValueError("unknown frame")
                lost = 0 if last is None else seq - last - 1
                last = seq
                print(f"{t} ep={ep:#x} lost={lost} {frame[32:32 + n].hex(' ')}", flush=True)

while True:
    try:
        observe(sys.argv[1])
    except (FileNotFoundError, ConnectionError):
        pass
    time.sleep(1)
```

控制，向右移动 100，再点击一次主键：

```python
import socket, struct, sys, time

MOVE, DOWN, UP = 1, 2, 4
sock = socket.socket(socket.AF_UNIX, socket.SOCK_DGRAM)

def send(flags, dx=0, dy=0, ttl_ms=100):
    now = time.monotonic_ns()
    sock.sendto(struct.pack("<4sHHQhhHHQ", b"RFC1", 2, 32, now, dx, dy, ttl_ms, flags, now), sys.argv[1])

send(MOVE, dx=100)
time.sleep(0.05)  # 等位移发完再按下，否则会变成拖动
send(DOWN)
time.sleep(0.05)
send(UP)
```
