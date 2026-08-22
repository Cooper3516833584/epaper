#include <GxEPD2_BW.h>
#include <U8g2_for_Adafruit_GFX.h>

// --- 极致内存优化设置 ---
// 1. 分页高度设为 20 (480x20)，极大降低 RAM 占用
// 2. 仅引用纯英文字体，避免 .rodata 溢出
#if defined (ESP8266)
GxEPD2_BW<GxEPD2_426_GDEQ0426T82, 20> display(GxEPD2_426_GDEQ0426T82(/*CS=D8*/ 15, /*DC=D2*/ 4, /*RST=D4*/ 2, /*BUSY=D1*/ 5));
#endif

U8G2_FOR_ADAFRUIT_GFX u8g2Fonts;

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n--- Hardware Check Start ---");

  // 初始化屏幕
  // 如果屏幕没反应，请检查接线，特别是 BUSY 和 RST
  display.init(115200); 
  
  u8g2Fonts.begin(display); 

  // 开始渲染
  drawCheckUI();
}

void loop() {
  // 保持空闲
}

void drawCheckUI() {
  display.setRotation(0); 
  
  // 使用极小的英文字体 (Helvetica Bold 12)
  u8g2Fonts.setFont(u8g2_font_helvB12_tf); 
  u8g2Fonts.setForegroundColor(GxEPD_BLACK);
  u8g2Fonts.setBackgroundColor(GxEPD_WHITE);
  u8g2Fonts.setFontMode(1); 

  display.firstPage();
  do {
    display.fillScreen(GxEPD_WHITE);

    // 绘制测试内容
    u8g2Fonts.setCursor(10, 30);
    u8g2Fonts.print("Hardware Test: PASS");
    
    u8g2Fonts.setCursor(10, 60);
    u8g2Fonts.print("ESP8266 + 4.2 E-Ink");
    
    // 画一个简单的图形验证驱动正常
    display.drawRect(10, 80, 200, 40, GxEPD_BLACK);
    display.drawLine(10, 80, 210, 120, GxEPD_BLACK);
    display.drawLine(10, 120, 210, 80, GxEPD_BLACK);

    u8g2Fonts.setCursor(10, 150);
    u8g2Fonts.print("Waiting for SD Card...");

  } while (display.nextPage());
  
  Serial.println("Display Refreshed.");
}