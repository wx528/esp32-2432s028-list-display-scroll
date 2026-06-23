# ESP32-2432S028 十行滚动消息显示

[English](README.en.md) | 中文

<p align="center">
  <img src="https://img.shields.io/badge/PlatformIO-ESPIDF%2FArduino-ff6600?style=flat&logo=platformio&logoColor=white" alt="PlatformIO">
  <img src="https://img.shields.io/badge/Hardware-ESP32--2432S028-C41E3A?style=flat" alt="ESP32-2432S028">
  <img src="https://img.shields.io/badge/Python-3.8%2B-3776AB?style=flat&logo=python&logoColor=white" alt="Python">
  <img src="https://img.shields.io/badge/Communication-USB%20Serial%20(UART)-0078D6?style=flat" alt="USB Serial">
</p>

基于 `esp32-2432s028-list-display` 改造的 ESP32-2432S028（CYD）项目。

在屏幕上固定显示 **10 行消息**，每行都可以通过 PC 端 Python 脚本经 USB 串口单独更新。**当某行文字超出内容区域时，新消息会自动从左到右滚动，默认持续 60 秒，滚动时间可配置。**

## 硬件

- 开发板：ESP32-2432S028（Cheap Yellow Display）
- 显示屏：ILI9341，240×320，SPI
- USB 转串口：CH340（识别为 COM5）

## 依赖

### ESP32 端

项目使用 PlatformIO，依赖已在 `platformio.ini` 中声明：

- `bodmer/TFT_eSPI @ ^2.5.43`

### PC 端

```bash
python -m venv .venv
.venv\Scripts\pip.exe install -r requirements.txt
.venv\Scripts\pip.exe install platformio
```

或只安装 `pyserial`：

```bash
pip install pyserial
```

## 编译烧录

> **注意**：这块板子需要手动进入下载模式，详见 `AGENTS.md` 中的实操经验。

```bash
# 使用项目内 venv 中的 PlatformIO
.venv\Scripts\pio.exe run --target upload
```

## 从 PC 更新指定行

```bash
# 在第 1 行显示文字（默认滚动 60 秒）
.venv\Scripts\python.exe scripts\send_message.py 1 "TEXT:god damn it"

# 简写，不带 TEXT: 前缀也可以
.venv\Scripts\python.exe scripts\send_message.py 1 "god damn it"

# 更新第 3 行，指定滚动 30 秒
.venv\Scripts\python.exe scripts\send_message.py 3 "Hello line 3" --scroll 30

# 更新第 4 行，不滚动
.venv\Scripts\python.exe scripts\send_message.py 4 "short text" --scroll 0

# 清空第 5 行
.venv\Scripts\python.exe scripts\send_message.py 5 CLEAR

# 清空所有行
.venv\Scripts\python.exe scripts\send_message.py --all CLEAR
```

## 串口通信协议

命令以换行符 `\n` 结尾：

| 命令 | 说明 | 示例 |
|------|------|------|
| `TEXT:<line>:<content>` | 在第 line 行显示内容，默认滚动 60 秒 | `TEXT:1:hello` |
| `TEXT:<line>:<content>:<seconds>` | 在第 line 行显示内容，并指定滚动秒数 | `TEXT:1:hello:30` |
| `CLEAR:<line>` | 清空第 line 行 | `CLEAR:5` |
| `CLEAR` | 清空所有行 | `CLEAR` |

`<line>` 为 1~10。

ESP32 返回更明确的状态：

| 响应 | 含义 |
|------|------|
| `OK:TEXT:<line>` | 第 line 行更新成功 |
| `OK:CLEAR:<line>` | 第 line 行清空成功 |
| `OK:CLEAR_ALL` | 全部清空成功 |
| `ERR:LINE_RANGE:<line>` | 行号不在 1~10 范围内 |
| `ERR:UNKNOWN_CMD:<cmd>` | 未知命令 |
| `ERR:MISSING_VALUE:<cmd>` | 命令缺少参数 |
| `ERR:BAD_FORMAT` | 命令格式错误 |
| `ERR:TOO_LONG` | 命令长度超过限制 |

Python 脚本会根据响应返回退出码：成功为 `0`，失败为 `1`。

## 显示布局

- 屏幕顶部显示标题 `ESP32-2432S028`
- 下方 10 行，行号 1~10 显示在左侧，内容显示在右侧
- 每行高度 28 像素，字体大小 2（约 16px）
- 当内容宽度超过右侧内容区域时，新消息会**从左到右滚动**
- 滚动默认持续 **60 秒**，到达设定时间后自动停止并恢复静态显示

## 自定义

- 修改默认内容：编辑 `src/main.cpp` 中 `lineStates` 数组的初始化
- 修改行数：调整 `MAX_LINES`、`lineHeight`、`lineStartY`
- 修改颜色：调整 `bgColor`、`titleColor`、`textColor`、`lineNumColor`
- 修改默认滚动时长：调整 `DEFAULT_SCROLL_SECONDS`
- 修改滚动速度：调整 `SCROLL_SPEED_MS`
- 中文显示：需要额外加载中文字库，默认仅支持 ASCII

## 引脚定义

在 `platformio.ini` 中通过 `build_flags` 配置：

| 功能 | GPIO |
|------|------|
| TFT_MISO | 12 |
| TFT_MOSI | 13 |
| TFT_SCLK | 14 |
| TFT_CS   | 15 |
| TFT_DC   | 2  |
| TFT_RST  | 4  |
| TFT_BL   | 21 |

## 相关仓库

- 前一阶段（十行静态消息显示）：https://github.com/wx528/esp32-2432s028-list-display
- 单条滚动消息：https://github.com/wx528/esp32-2432s028-wired-message
- 最初滚动文字示例：https://github.com/wx528/esp32-2432s028-scrolling-text
