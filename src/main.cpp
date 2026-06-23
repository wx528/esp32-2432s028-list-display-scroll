#include <TFT_eSPI.h>

TFT_eSPI tft = TFT_eSPI();

// 颜色配置
const uint16_t bgColor = TFT_BLACK;
const uint16_t titleColor = TFT_CYAN;
const uint16_t textColor = TFT_WHITE;
const uint16_t lineNumColor = TFT_YELLOW;

// 行配置
const uint8_t MAX_LINES = 10;
const int16_t lineStartY = 40;       // 第一行起始 Y
const int16_t lineHeight = 28;       // 每行高度
const int16_t lineNumX = 5;          // 行号 X 位置
const int16_t textStartX = 35;       // 文字起始 X
const uint8_t textFont = 2;          // 字体 2，约 16px

// 滚动配置
const uint32_t DEFAULT_SCROLL_SECONDS = 60; // 新消息默认滚动 60 秒
const uint32_t MAX_SCROLL_SECONDS = 3600;   // 最大滚动 1 小时
const uint16_t SCROLL_SPEED_MS = 30;        // 每 30ms 移动 1 像素

// 每行状态
struct LineState {
  String text;
  uint16_t textWidth = 0;
  bool scrolling = false;
  uint32_t scrollStartMs = 0;
  uint32_t scrollDurationMs = 0;
  int16_t offsetX = 0;
  uint32_t lastUpdateMs = 0;
};

LineState lineStates[MAX_LINES];

int16_t contentWidth = 0; // 内容区域宽度，在 setup 中计算

// 串口命令相关
String inputBuffer = "";
const size_t MAX_CMD_LENGTH = 256;

// 清屏并绘制标题
void drawTitle() {
  tft.setTextColor(titleColor, bgColor);
  tft.setTextDatum(MC_DATUM);
  tft.drawString("ESP32-2432S028", tft.width() / 2, 18, 4);
}

// 仅绘制/更新内容区域（不碰行号）
void drawLineContent(uint8_t index) {
  int16_t y = lineStartY + index * lineHeight;

  // 先清除内容区域背景
  tft.fillRect(textStartX, y, contentWidth, lineHeight, bgColor);

  // 设置内容区域为视口，避免文字覆盖左侧行号
  tft.setViewport(textStartX, y, contentWidth, lineHeight);
  tft.setTextColor(textColor, bgColor);
  tft.setTextDatum(TL_DATUM);

  int16_t x = 0;
  if (lineStates[index].scrolling) {
    x = lineStates[index].offsetX;
  }

  tft.drawString(lineStates[index].text.c_str(), x, 6, textFont);
  tft.resetViewport();
}

// 绘制单行（包括行号和内容）
void drawLine(uint8_t index) {
  int16_t y = lineStartY + index * lineHeight;

  // 先擦除这一行区域
  tft.fillRect(0, y, tft.width(), lineHeight, bgColor);

  // 绘制行号（1-based）
  tft.setTextColor(lineNumColor, bgColor);
  tft.setTextDatum(TL_DATUM);
  char numStr[4];
  snprintf(numStr, sizeof(numStr), "%2d", index + 1);
  tft.drawString(numStr, lineNumX, y + 6, textFont);

  // 绘制文字内容
  drawLineContent(index);
}

// 重绘所有行
void redrawAllLines() {
  for (uint8_t i = 0; i < MAX_LINES; i++) {
    drawLine(i);
  }
}

// 解析 value 末尾的可选滚动秒数，例如 "hello:30"
void parseContentAndScroll(const String& value, String& content, uint32_t& scrollSeconds) {
  content = value;
  scrollSeconds = DEFAULT_SCROLL_SECONDS;

  int lastColon = value.lastIndexOf(':');
  if (lastColon >= 0) {
    String suffix = value.substring(lastColon + 1);
    bool isNumber = suffix.length() > 0 && suffix.length() <= 5;
    for (int i = 0; i < suffix.length() && isNumber; i++) {
      if (!isDigit(suffix.charAt(i))) {
        isNumber = false;
      }
    }
    if (isNumber) {
      scrollSeconds = suffix.toInt();
      if (scrollSeconds > MAX_SCROLL_SECONDS) {
        scrollSeconds = MAX_SCROLL_SECONDS;
      }
      content = value.substring(0, lastColon);
    }
  }
}

// 启动/停止某行的滚动
void startScroll(uint8_t index, uint32_t scrollSeconds) {
  LineState& state = lineStates[index];
  state.textWidth = tft.textWidth(state.text.c_str(), textFont);
  state.scrolling = false;
  state.offsetX = 0;

  // 只有文字超出内容区域且滚动时长大于 0 时才滚动
  if (state.textWidth > contentWidth && scrollSeconds > 0) {
    state.scrolling = true;
    state.scrollStartMs = millis();
    state.scrollDurationMs = scrollSeconds * 1000UL;
    state.lastUpdateMs = millis();
  }
}

// 解析并执行命令
// 协议：
//   TEXT:<line>:<content>            更新第 line 行文字，默认滚动 60 秒
//   TEXT:<line>:<content>:<seconds>  更新第 line 行文字，并指定滚动秒数
//   CLEAR:<line>                     清空第 line 行
//   CLEAR                            清空所有行
void handleCommand(const String& cmd, const String& lineStr, const String& value) {
  uint8_t lineIndex = lineStr.toInt();

  if (lineIndex < 1 || lineIndex > MAX_LINES) {
    Serial.println("ERR:LINE_RANGE:" + lineStr);
    return;
  }

  uint8_t idx = lineIndex - 1;  // 转为 0-based

  if (cmd == "TEXT") {
    String content;
    uint32_t scrollSeconds;
    parseContentAndScroll(value, content, scrollSeconds);

    lineStates[idx].text = content;
    startScroll(idx, scrollSeconds);
    drawLine(idx);
    Serial.println("OK:TEXT:" + lineStr);
  }
  else if (cmd == "CLEAR") {
    lineStates[idx].text = "";
    lineStates[idx].textWidth = 0;
    lineStates[idx].scrolling = false;
    lineStates[idx].offsetX = 0;
    drawLine(idx);
    Serial.println("OK:CLEAR:" + lineStr);
  }
  else {
    Serial.println("ERR:UNKNOWN_CMD:" + cmd);
  }
}

void handleClearAll() {
  for (uint8_t i = 0; i < MAX_LINES; i++) {
    lineStates[i].text = "";
    lineStates[i].textWidth = 0;
    lineStates[i].scrolling = false;
    lineStates[i].offsetX = 0;
  }
  redrawAllLines();
  Serial.println("OK:CLEAR_ALL");
}

void processSerial() {
  while (Serial.available()) {
    char c = Serial.read();

    if (c == '\n') {
      inputBuffer.trim();

      if (inputBuffer.length() > 0) {
        // 处理 CLEAR（无参数）
        if (inputBuffer == "CLEAR") {
          handleClearAll();
          inputBuffer = "";
          continue;
        }

        // 分割命令、行号、内容
        int firstColon = inputBuffer.indexOf(':');

        if (firstColon > 0) {
          String cmd = inputBuffer.substring(0, firstColon);
          String rest = inputBuffer.substring(firstColon + 1);

          int secondColon = rest.indexOf(':');

          if (secondColon >= 0) {
            String lineStr = rest.substring(0, secondColon);
            String value = rest.substring(secondColon + 1);
            handleCommand(cmd, lineStr, value);
          } else {
            // 只有命令和行号，例如 CLEAR:3
            if (cmd == "CLEAR") {
              handleCommand("CLEAR", rest, "");
            } else {
              Serial.println("ERR:MISSING_VALUE:" + cmd);
            }
          }
        } else {
          Serial.println("ERR:BAD_FORMAT");
        }
      }

      inputBuffer = "";
    }
    else if (c != '\r') {
      inputBuffer += c;

      if (inputBuffer.length() > MAX_CMD_LENGTH) {
        inputBuffer = "";
        Serial.println("ERR:TOO_LONG");
      }
    }
  }
}

// 更新所有正在滚动的行
void updateScrolling() {
  uint32_t now = millis();

  for (uint8_t i = 0; i < MAX_LINES; i++) {
    LineState& state = lineStates[i];

    if (!state.scrolling) continue;

    // 滚动时间到，停止并恢复静态显示
    if (now - state.scrollStartMs >= state.scrollDurationMs) {
      state.scrolling = false;
      state.offsetX = 0;
      drawLineContent(i);
      continue;
    }

    // 按速度移动
    if (now - state.lastUpdateMs >= SCROLL_SPEED_MS) {
      state.offsetX++;

      // 当文本完全移出右侧后，从左侧重新进入
      if (state.offsetX >= contentWidth) {
        state.offsetX = -state.textWidth;
      }

      state.lastUpdateMs = now;
      drawLineContent(i);
    }
  }
}

void setup() {
  Serial.begin(115200);
  delay(100);
  Serial.println("ESP32-2432S028 List Display Ready");

  // 初始化显示屏
  tft.init();
  tft.setRotation(0);  // 竖屏 240x320
  tft.fillScreen(bgColor);
  tft.setSwapBytes(true);

  // 开启背光
  pinMode(TFT_BL, OUTPUT);
  digitalWrite(TFT_BL, HIGH);

  // 计算内容区域宽度
  contentWidth = tft.width() - textStartX;

  // 绘制标题
  drawTitle();

  // 初始化默认文字
  for (uint8_t i = 0; i < MAX_LINES; i++) {
    lineStates[i].text = "Waiting...";
  }

  redrawAllLines();
}

void loop() {
  processSerial();
  updateScrolling();
  delay(10);  // 小幅延时，减少 CPU 占用
}
