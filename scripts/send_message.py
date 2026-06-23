#!/usr/bin/env python3
"""
通过 USB 串口向 ESP32 的指定行发送消息。

用法示例：
    python scripts/send_message.py 1 "TEXT:god damn it"
    python scripts/send_message.py 3 "Hello line 3"
    python scripts/send_message.py 5 CLEAR
    python scripts/send_message.py --all CLEAR
    python scripts/send_message.py 1 "hello" --scroll 30

协议：
    TEXT:<line>:<content>             在第 line 行显示文字（line 为 1~10），默认滚动 60 秒
    TEXT:<line>:<content>:<seconds>   在第 line 行显示文字，并指定滚动秒数
    CLEAR:<line>            清空第 line 行
    CLEAR                   清空所有行

ESP32 返回：
    OK:TEXT:1               第 1 行更新成功
    OK:CLEAR:5              第 5 行清空成功
    OK:CLEAR_ALL            全部清空成功
    ERR:LINE_RANGE:15       行号越界
    ERR:UNKNOWN_CMD:FOO     未知命令
"""

import argparse
import sys
import time

import serial

# Windows 控制台默认代码页可能不是 UTF-8，强制设为 UTF-8 以便中文帮助/提示正常显示
if sys.platform == "win32":
    import ctypes
    ctypes.windll.kernel32.SetConsoleOutputCP(65001)
    sys.stdout.reconfigure(encoding="utf-8")
    sys.stderr.reconfigure(encoding="utf-8")


def read_response(ser: serial.Serial, timeout: float) -> str | None:
    """读取一行响应，超时返回 None。"""
    deadline = time.time() + timeout
    while time.time() < deadline:
        if ser.in_waiting > 0:
            line = ser.readline().decode("utf-8", errors="ignore").strip()
            if line:
                return line
        time.sleep(0.01)
    return None


def send_command(
    port: str,
    baudrate: int,
    command: str,
    timeout: float = 2.0,
    max_retries: int = 1,
) -> tuple[str, bool]:
    """
    向 ESP32 发送命令并等待响应。

    返回值: (response, is_ok)
    - response: 原始响应字符串
    - is_ok: 是否成功（以 OK: 开头）
    """
    with serial.Serial(port, baudrate, timeout=timeout) as ser:
        # 等待 ESP32 启动/稳定，并清空启动信息
        time.sleep(0.3)
        ser.reset_input_buffer()

        for attempt in range(max_retries + 1):
            ser.write((command + "\n").encode("utf-8"))
            ser.flush()

            response = read_response(ser, timeout)

            if response:
                if response.startswith("OK:"):
                    return response, True
                if response.startswith("ERR:"):
                    return response, False

                # 收到启动信息说明 ESP32 刚复位，命令可能没被处理，重试
                if "Ready" in response and attempt < max_retries:
                    time.sleep(0.3)
                    ser.reset_input_buffer()
                    continue

                # 其他未知响应，直接返回
                return response, False

            # 无响应且还有重试次数，再试一次
            if attempt < max_retries:
                time.sleep(0.3)
                ser.reset_input_buffer()

        return "(no response)", False


def build_command(line: int | None, message: str, scroll: int = 60) -> str:
    """根据行号和用户输入构造串口命令。"""
    message = message.strip()

    # CLEAR 命令特殊处理
    if message.upper() == "CLEAR":
        if line is None:
            return "CLEAR"
        return f"CLEAR:{line}"

    # 如果用户输入已包含 TEXT: 前缀，去掉它（因为我们要自己加行号）
    prefix = "TEXT:"
    if message.upper().startswith(prefix):
        content = message[len(prefix):]
    else:
        content = message

    if line is None:
        raise ValueError("必须指定行号，或使用 --all 发送 CLEAR")

    command = f"TEXT:{line}:{content}"
    # 默认滚动时长与固件默认值一致，为保持协议简洁，默认不追加秒数字段
    if scroll != 60:
        command += f":{scroll}"
    return command


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Send a message to a specific line on ESP32 via USB Serial."
    )
    parser.add_argument(
        "line",
        nargs="?",
        type=int,
        help="Line number (1~10) to update",
    )
    parser.add_argument(
        "message",
        help="Message or command to send",
    )
    parser.add_argument(
        "--all",
        action="store_true",
        help="Send CLEAR to all lines (only valid with CLEAR command)",
    )
    parser.add_argument(
        "--port",
        default="COM5",
        help="Serial port connected to ESP32 (default: COM5)",
    )
    parser.add_argument(
        "--baud",
        type=int,
        default=115200,
        help="Baud rate (default: 115200)",
    )
    parser.add_argument(
        "--timeout",
        type=float,
        default=2.0,
        help="Serial read timeout in seconds (default: 2.0)",
    )
    parser.add_argument(
        "--scroll",
        type=int,
        default=60,
        help="新消息滚动时长（秒），默认 60；设为 0 表示不滚动（仅 TEXT 有效）",
    )
    args = parser.parse_args()

    if args.all:
        line = None
        if args.line is not None:
            print("--all 与 line 不能同时指定", file=sys.stderr)
            return 1
    else:
        if args.line is None:
            print("必须指定行号（1~10）", file=sys.stderr)
            return 1
        if not 1 <= args.line <= 10:
            print("行号必须在 1~10 之间", file=sys.stderr)
            return 1
        line = args.line

    try:
        command = build_command(line, args.message, args.scroll)
        response, is_ok = send_command(args.port, args.baud, command, args.timeout)
        print(response)
        return 0 if is_ok else 1
    except serial.SerialException as exc:
        print(f"Serial error: {exc}", file=sys.stderr)
        return 1
    except Exception as exc:
        print(f"Error: {exc}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
