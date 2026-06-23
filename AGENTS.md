# Agent Notes

本项目位于 `E:\Projects\00test\esp32-2432s028-list-display-scroll`，是基于 `esp32-2432s028-list-display` 改造的十行滚动消息显示项目。

## 烧录特别注意（实操经验）

这块 ESP32-2432S028（Cheap Yellow Display / CYD）板载 CH340 USB 转串口，**自动下载电路在这块板子上不起作用**。经过多次实操，确认以下流程最可靠。

### 标准烧录流程

1. **先按住 BOOT 按钮，不要松开**
2. 运行 PlatformIO 上传命令：
   ```powershell
   .venv\Scripts\pio.exe run --target upload
   ```
3. 观察命令输出，当出现 `Serial port COM5` 并开始打印 `Connecting.....` 时，**松开 BOOT 按钮**
4. 等待上传完成，出现 `========================= [SUCCESS] ...`
5. **上传成功后，按一下 RST（EN）按钮**，让 ESP32 从正常启动模式运行程序
6. 此时屏幕会显示内容，ESP32 会通过串口打印 `ESP32-2432S028 List Display Ready`

滚动效果只在文字长度超过右侧内容区域时触发，行编号始终保持静止。

> **关键经验**：如果只松 BOOT 不按 RST，ESP32 可能还停留在下载模式相关状态，后续 Python 串口通信会收不到 `OK:` 响应。所以**第五步按 RST 是必须的**。

### 常见错误

#### 1. 上传时提示 Wrong boot mode

```
A fatal error occurred: Failed to connect to ESP32: Wrong boot mode detected (0x13)!
The chip needs to be in download mode.
```

原因：BOOT 没按住，或者松得太早。

解决办法：重新按住 BOOT，再跑一次上传命令，直到出现 `Connecting.....` 再松。

#### 2. 上传成功但 Python 发消息没反应

原因：上传完成后没有按 RST，ESP32 没有进入正常程序运行模式。

解决办法：按一下 RST 按钮，等屏幕显示内容后再用 Python 发消息。

#### 3. Python 第一次发消息返回启动信息

例如返回 `ESP32-2432S028 List Display Ready` 而不是 `OK:TEXT:1`。

原因：Python 打开串口时触发了 ESP32 复位。Python 脚本已内置自动重试机制，通常第二次会成功返回 `OK:`。

## 串口通信

- 波特率：115200
- 端口：COM5（在 `platformio.ini` 中配置）
- Python 脚本：`scripts/send_message.py`
- 依赖：`pyserial`（已安装在项目 `.venv` 中）

### 协议

命令以 `\n` 结尾：

| 命令 | 说明 | 示例 |
|------|------|------|
| `TEXT:<line>:<content>` | 在第 line 行显示内容，默认滚动 60 秒 | `TEXT:1:hello` |
| `TEXT:<line>:<content>:<seconds>` | 在第 line 行显示内容，并指定滚动秒数 | `TEXT:1:hello:30` |
| `CLEAR:<line>` | 清空第 line 行 | `CLEAR:5` |
| `CLEAR` | 清空所有行 | `CLEAR` |

`<line>` 范围是 1~10。

ESP32 返回更明确的状态：

| 响应 | 含义 |
|------|------|
| `OK:TEXT:<line>` | 第 line 行更新成功 |
| `OK:CLEAR:<line>` | 第 line 行清空成功 |
| `OK:CLEAR_ALL` | 全部清空成功 |
| `ERR:LINE_RANGE:<line>` | 行号越界 |
| `ERR:UNKNOWN_CMD:<cmd>` | 未知命令 |
| `ERR:MISSING_VALUE:<cmd>` | 缺少参数 |
| `ERR:BAD_FORMAT` | 格式错误 |
| `ERR:TOO_LONG` | 命令太长 |

### Python 脚本用法

```powershell
# 在第 1 行显示文字（默认滚动 60 秒）
.venv\Scripts\python.exe scripts\send_message.py 1 "TEXT:god damn it"

# 简写
.venv\Scripts\python.exe scripts\send_message.py 1 "god damn it"

# 指定滚动 30 秒
.venv\Scripts\python.exe scripts\send_message.py 1 "hello world" --scroll 30

# 不滚动
.venv\Scripts\python.exe scripts\send_message.py 1 "short" --scroll 0

# 清空第 5 行
.venv\Scripts\python.exe scripts\send_message.py 5 CLEAR

# 清空所有行
.venv\Scripts\python.exe scripts\send_message.py --all CLEAR
```

Python 脚本会自动处理 ESP32 复位时的启动信息，并等待 `OK:` 或 `ERR:` 响应。成功时退出码为 `0`，失败时为 `1`。

## 显示布局

- 标题在屏幕顶部
- 下方 10 行，每行高度 28 像素
- 行号显示在左侧（黄色），内容显示在右侧（白色）
- 字体大小 2（约 16px）
- 新消息超出内容区域时，内容会**从左到右滚动**，默认持续 60 秒
- 滚动结束后自动恢复为静态左对齐显示

## 相关仓库

- 前一阶段（十行静态消息显示）：https://github.com/wx528/esp32-2432s028-list-display
- 单条滚动消息：https://github.com/wx528/esp32-2432s028-wired-message
- 最初滚动文字示例：https://github.com/wx528/esp32-2432s028-scrolling-text
