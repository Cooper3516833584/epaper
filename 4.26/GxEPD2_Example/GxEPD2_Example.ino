#include <GxEPD2_BW.h>
#include <U8g2_for_Adafruit_GFX.h>

// --- 硬件与内存配置 ---
// 分页高度设为 40 (480x40)，这是 ESP8266 的安全线
#if defined (ESP8266)
GxEPD2_BW<GxEPD2_426_GDEQ0426T82, 40> display(GxEPD2_426_GDEQ0426T82(/*CS=15*/ SS, /*DC=4*/ 4, /*RST=2*/ 2, /*BUSY=5*/ 5));
#endif

U8G2_FOR_ADAFRUIT_GFX u8g2Fonts;

void setup() {
  Serial.begin(115200);
  delay(100);
  Serial.println("\n--- 系统启动 ---");

  // 1. 初始化屏幕
  // 注意：如果上电后屏幕没反应，尝试按一下板子上的 RST 复位键
  display.init(115200);
  
  // 2. 绑定字体库
  u8g2Fonts.begin(display); 

  // 3. 执行渲染
  renderUI();
}

void loop() {
  // 空闲循环
}

void renderUI() {
  display.setRotation(0); // 竖屏模式
  
  // 字体设置：使用 standard 的文泉驿 12pt 字体 (包含 GB2312 常用汉字)
  // 这种字体比之前的 Unifont 更好看，且体积适中
  u8g2Fonts.setFont(u8g2_font_wqy12_t_gb2312); 
  u8g2Fonts.setForegroundColor(GxEPD_BLACK);
  u8g2Fonts.setBackgroundColor(GxEPD_WHITE);
  u8g2Fonts.setFontMode(1); // 透明背景

  display.firstPage();
  do {
    display.fillScreen(GxEPD_WHITE);

    // 绘制测试内容
    u8g2Fonts.setCursor(20, 40);
    u8g2Fonts.print("墨水屏驱动成功！");
    
    u8g2Fonts.setCursor(20, 80);
    u8g2Fonts.print("型号: GDEQ0426T82");
    
    u8g2Fonts.setCursor(20, 120);
    u8g2Fonts.print("分辨率: 480x800");

    // 画一个矩形框表示进度条
    display.drawRect(20, 150, 400, 20, GxEPD_BLACK);
    display.fillRect(20, 150, 200, 20, GxEPD_BLACK);
    
    u8g2Fonts.setCursor(20, 200);
    u8g2Fonts.print("English Text Test: OK");

  } while (display.nextPage());
  
  Serial.println(">>> 页面刷新完成 <<<");
}