#include <GxEPD2_BW.h>
#include <Adafruit_GFX.h>
#include <SPI.h>
#include <SD.h>

// --- 硬件定义 ---
#define EPD_CS   PA4
#define EPD_DC   PA3
#define EPD_RST  PA2
#define EPD_BUSY PA1
#define SD_CS    PB0 

// 按键定义 (支持上拉输入，按键另一端接地)
#define BTN_PREV PB1
#define BTN_NEXT PB11

// --- 🚀 核心优化点：显存高度从 40 改为 200 ---
// STM32F103 RAM 够大，这样可以把 I/O 操作次数减少 80%！
// ✅ 修正后的代码 (高度 80，占用约 4.6KB 内存，非常安全)
GxEPD2_BW<GxEPD2_426_GDEQ0426T82, 80> display(GxEPD2_426_GDEQ0426T82(EPD_CS, EPD_DC, EPD_RST, EPD_BUSY));

File fontFile;
File bookFile;
unsigned long bookOffset = 0; // 当前阅读位置
String pageContent = "";      // 当前页内容的缓存

void setup() {
  Serial.begin(115200);
  
  // 按键初始化
  pinMode(BTN_PREV, INPUT_PULLUP);
  pinMode(BTN_NEXT, INPUT_PULLUP);

  // 硬件防冲突
  pinMode(EPD_CS, OUTPUT); digitalWrite(EPD_CS, HIGH);
  pinMode(SD_CS, OUTPUT);  digitalWrite(SD_CS, HIGH);
  
  SPI.begin();
  // 🚀 SD卡提速：尝试使用更高的频率 (如果不稳定可去掉)
  if (!SD.begin(SD_CS)) {
    Serial.println("SD Error");
    return;
  }

  // 预先打开字库 (提速)
  if (SD.exists("HZK16")) {
    fontFile = SD.open("HZK16", FILE_READ);
  }

  display.init(0); // 0=不输出调试信息，略微提速

  // 加载第一页
  loadPage(0);
  refreshScreen();
}

void loop() {
  // 简单的按键检测
  if (digitalRead(BTN_NEXT) == LOW) {
    delay(50); // 消抖
    if (digitalRead(BTN_NEXT) == LOW) {
      Serial.println("Next Page >>");
      // 翻页逻辑：当前位置 + 刚才读的长度
      loadPage(bookOffset + pageContent.length());
      refreshScreen();
      while(digitalRead(BTN_NEXT) == LOW); // 等待松开
    }
  }

  if (digitalRead(BTN_PREV) == LOW) {
    delay(50);
    if (digitalRead(BTN_PREV) == LOW) {
      Serial.println("<< Prev Page");
      // 简单回退：大概退 600 字节 (不太精准，但够用)
      unsigned long newPos = (bookOffset > 600) ? (bookOffset - 600) : 0;
      loadPage(newPos);
      refreshScreen();
      while(digitalRead(BTN_PREV) == LOW);
    }
  }
}

// --- 读取一页文本到内存 ---
void loadPage(unsigned long offset) {
  if (!SD.exists("book.txt")) {
    pageContent = "Error: book.txt not found!";
    return;
  }

  bookFile = SD.open("book.txt", FILE_READ);
  if (bookFile) {
    bookOffset = offset; // 更新全局进度
    bookFile.seek(bookOffset);
    
    pageContent = "";
    int charCount = 0;
    // 读取约 500 个字节 (根据屏幕能放下的字数估算)
    // 480x800 满屏大概能放 600-700 字，留点余量
    while (bookFile.available() && charCount < 650) {
      char c = bookFile.read();
      pageContent += c;
      charCount++;
    }
    bookFile.close();
  }
}

// --- 汉字绘制核心 (复用之前的逻辑) ---
void drawChinese(int x, int y, uint8_t highByte, uint8_t lowByte) {
  long offset = ((highByte - 0xA1) * 94 + (lowByte - 0xA1)) * 32;
  if (!fontFile) return;
  
  uint8_t buffer[32];
  fontFile.seek(offset);
  fontFile.read(buffer, 32);

  for (int i = 0; i < 16; i++) {
    for (int j = 0; j < 2; j++) {
      uint8_t b = buffer[i * 2 + j];
      for (int k = 0; k < 8; k++) {
        if (b & (0x80 >> k)) display.drawPixel(x + j * 8 + k, y + i, GxEPD_BLACK);
      }
    }
  }
}

void refreshScreen() {
  display.setRotation(0);
  display.firstPage(); // 开始分页循环 (现在只有 4 次循环了！)
  do {
    display.fillScreen(GxEPD_WHITE);
    
    // 顶部状态栏
    display.fillRect(0, 0, 480, 24, GxEPD_BLACK);
    display.setTextColor(GxEPD_WHITE); 
    display.setTextSize(2);
    display.setCursor(5, 5);
    display.print("STM32 Reader"); 
    
    // 显示进度
    display.setCursor(300, 5);
    display.print(bookOffset);

    // 绘制正文
    int cursorX = 10;
    int cursorY = 40; // 正文起始 Y
    int lineHeight = 20;

    for (unsigned int i = 0; i < pageContent.length(); i++) {
      uint8_t b1 = pageContent[i];

      // 处理换行符 (兼容 Windows \r\n 和 Unix \n)
      if (b1 == '\r') continue; 
      if (b1 == '\n') {
        cursorX = 10;
        cursorY += lineHeight;
        continue;
      }
      
      if (cursorX > 450) { // 自动换行
        cursorX = 10;
        cursorY += lineHeight;
      }
      if (cursorY > 780) break; // 超出屏幕底部

      // 🚀 性能优化：如果文字不在当前显存分块范围内，跳过绘制！
      // 这是一个高级优化，但 GxEPD2 内部已经做了裁剪，
      // 我们这里不做复杂判断，依赖 GxEPD2 的裁剪即可。

      if (b1 < 128) { // 英文
        display.setCursor(cursorX, cursorY + 12);
        display.setTextColor(GxEPD_BLACK);
        display.print((char)b1);
        cursorX += 12;
      } else { // 中文
        if (i + 1 < pageContent.length()) {
          uint8_t b2 = pageContent[i+1];
          drawChinese(cursorX, cursorY, b1, b2);
          cursorX += 16;
          i++;
        }
      }
    }

  } while (display.nextPage());
  Serial.println("Page Refreshed");
}