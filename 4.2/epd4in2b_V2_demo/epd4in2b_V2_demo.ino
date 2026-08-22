/* Includes ------------------------------------------------------------------*/
#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <WiFiClient.h>
#include <ArduinoJson.h> 
#include <time.h>
#include "DEV_Config.h"
#include "EPD.h"
#include "GUI_Paint.h"

/* ================= 用户配置 ================= */
const char* ssid     = "YOUR_WIFI_SSID";     
const char* password = "YOUR_WIFI_PASSWORD"; 

String latitude = "39.90"; 
String longitude = "116.40";

/* ================================================= */

#define EPD_WIDTH   400
#define EPD_HEIGHT  300
#define HALF_HEIGHT 150 

struct tm timeinfo;
String weatherStr = "Loading";
int temperature = 0;
unsigned long lastUpdate = 0;
const unsigned long updateInterval = 60000; 

const char* weekDays[7] = {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"};
int daysInMonth[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

/* 函数声明 */
void updateTimeAndWeather();
void refreshScreen();
void drawBlackLayer(int partIndex);
void drawRedLayer(int partIndex);
void getWeatherOpenMeteo();

void setup()
{
  Serial.begin(115200);
  DEV_Module_Init();
  EPD_4IN2B_V2_Init();
  EPD_4IN2B_V2_Clear();
  
  WiFi.begin(ssid, password);
  int retry = 0;
  while (WiFi.status() != WL_CONNECTED && retry < 20) {
    delay(500);
    retry++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    configTime(8 * 3600, 0, "ntp.aliyun.com", "pool.ntp.org");
    time_t now = time(nullptr);
    while (now < 100000) {
      delay(500);
      now = time(nullptr);
    }
    getLocalTime(&timeinfo);
    getWeatherOpenMeteo();
  }

  refreshScreen();
  lastUpdate = millis();
}

void loop()
{
  if (millis() - lastUpdate > updateInterval) {
    lastUpdate = millis();
    updateTimeAndWeather();
    refreshScreen();
  }
}

void updateTimeAndWeather() {
  if (WiFi.status() == WL_CONNECTED) {
    time_t now = time(nullptr);
    if (now > 100000) getLocalTime(&timeinfo);
    getWeatherOpenMeteo();
  } else {
    getLocalTime(&timeinfo);
  }
}

/* ================= 屏幕刷新逻辑 ================= */
void refreshScreen() {
  UBYTE *Image;
  UWORD Imagesize = ((EPD_WIDTH % 8 == 0) ? (EPD_WIDTH / 8 ) : (EPD_WIDTH / 8 + 1)) * HALF_HEIGHT;
  if ((Image = (UBYTE *)malloc(Imagesize)) == NULL) return;

  EPD_4IN2B_V2_Init();

  // --- 1. 绘制黑色层 ---
  for (int i = 0; i < 2; i++) {
    Paint_NewImage(Image, EPD_WIDTH, HALF_HEIGHT, 0, WHITE);
    Paint_SelectImage(Image);
    Paint_Clear(WHITE); 
    drawBlackLayer(i); 
    EPD_4IN2B_V2_SendHalfBimage(i, Image);
  }

  // --- 2. 绘制红色层 ---
  for (int i = 0; i < 2; i++) {
    Paint_NewImage(Image, EPD_WIDTH, HALF_HEIGHT, 0, WHITE);
    Paint_SelectImage(Image);
    Paint_Clear(WHITE); 
    drawRedLayer(i); 
    EPD_4IN2B_V2_SendHalfRYimage(i, Image);
  }

  EPD_4IN2B_V2_TurnOnDisplay();
  free(Image);
  EPD_4IN2B_V2_Sleep(); 
}

/* ================= 黑色层绘制 ================= */
void drawBlackLayer(int partIndex) {
  int yOffset = partIndex * HALF_HEIGHT; 

  int calX = 10;
  int colW = 38;
  int rowH = 35; 
  
  // 布局核心：
  // Row 0 Y=80 (结束115) -> 上半屏
  // Row 1 Y=115 (结束150) -> 上半屏 (刚好贴边)
  // Row 2 Y=150 (开始150) -> 下半屏 (完美衔接)
  int startY_Top = 80; 
  int startY_Bot = 150; 

  // --- 辅助绘图：混合颜色逻辑 ---
  
  // 数字：使用正常逻辑 (BLACK前景, WHITE背景) -> V4.0验证成功
  auto drawNum = [&](int x, int y, int num, sFONT* font) {
    int localY = y - yOffset;
    if (localY >= 0 && localY + font->Height <= HALF_HEIGHT) {
      Paint_DrawNum(x, localY, num, font, BLACK, WHITE);
    }
  };
  
  // 字符串：使用反转逻辑 (WHITE前景, BLACK背景) -> V5.0验证成功
  auto drawStr = [&](int x, int y, const char* str, sFONT* font) {
    int localY = y - yOffset;
    if (localY >= -5 && localY + font->Height <= HALF_HEIGHT + 5) {
      Paint_DrawString_EN(x, localY, str, font, WHITE, BLACK);
    }
  };

  // 线条：使用正常逻辑 (BLACK) -> V4.0验证成功
  auto drawLine = [&](int x1, int y1, int x2, int y2) {
    int ly1 = y1 - yOffset;
    int ly2 = y2 - yOffset;
    if (ly1 > HALF_HEIGHT || ly2 < 0) return; 
    if (ly1 < 0) ly1 = 0;
    if (ly2 > HALF_HEIGHT - 1) ly2 = HALF_HEIGHT - 1;
    Paint_DrawLine(x1, ly1, x2, ly2, BLACK, DOT_PIXEL_1X1, LINE_STYLE_SOLID);
  };

  // --- 1. 顶部日期 ---
  char dateHeader[30];
  sprintf(dateHeader, "%d.%02d.%02d", timeinfo.tm_year + 1900, timeinfo.tm_mon + 1, timeinfo.tm_mday);
  drawStr(calX + 5, 15, dateHeader, &Font24);

  // --- 2. 星期表头 ---
  const char* miniWeek[] = {"Su", "Mo", "Tu", "We", "Th", "Fr", "Sa"};
  for(int i=0; i<7; i++) {
     drawStr(calX + i*colW + 8, 45, miniWeek[i], &Font16);
  }
  drawLine(calX, 70, calX + 7*colW, 70); // 表头线

  // --- 3. 日历网格与数字 ---
  struct tm firstDay = timeinfo;
  firstDay.tm_mday = 1;
  mktime(&firstDay);
  int startWeekDay = firstDay.tm_wday; 
  int currentYear = timeinfo.tm_year + 1900;
  if ((currentYear % 4 == 0 && currentYear % 100 != 0) || (currentYear % 400 == 0)) daysInMonth[1] = 29; else daysInMonth[1] = 28;
  int totalDays = daysInMonth[timeinfo.tm_mon];
  int totalRows = (startWeekDay + totalDays + 6) / 7;

  for (int r = 0; r < 6; r++) {
    int rowY;
    // 强制分屏：前两行(0,1)用Top坐标，后四行(2,3,4,5)用Bot坐标
    if (r < 2) rowY = startY_Top + r * rowH;
    else       rowY = startY_Bot + (r - 2) * rowH;

    if (r < totalRows) {
       // 画横线
       drawLine(calX, rowY + rowH, calX + 7*colW, rowY + rowH);
       
       for (int c = 0; c < 7; c++) {
          int x = calX + c * colW;
          // 画竖线
          if (c == 0) drawLine(x, rowY, x, rowY + rowH); 
          drawLine(x + colW, rowY, x + colW, rowY + rowH);

          // 画数字
          int dayNum = r * 7 + c - startWeekDay + 1;
          if (dayNum > 0 && dayNum <= totalDays) {
             int numX = x + (dayNum < 10 ? 12 : 6); 
             drawNum(numX, rowY + 8, dayNum, &Font20);
          }
       }
    }
  }

  // --- 4. 右侧信息 ---
  int dividerX = 285;
  int rightX = dividerX + 15;
  drawLine(dividerX, 10, dividerX, 290); 

  char timeStr[10];
  sprintf(timeStr, "%02d:%02d", timeinfo.tm_hour, timeinfo.tm_min);
  drawStr(rightX, 40, timeStr, &Font24);
  drawStr(rightX, 75, weekDays[timeinfo.tm_wday], &Font16);
  
  char tempStr[10];
  sprintf(tempStr, "%d C", temperature);
  drawStr(rightX, 200, tempStr, &Font24);
  drawStr(rightX, 235, weatherStr.c_str(), &Font16);
}

/* ================= 红色层绘制 ================= */
void drawRedLayer(int partIndex) {
  int yOffset = partIndex * HALF_HEIGHT; 
  int calX = 10;
  int colW = 38;
  int rowH = 35;
  // 保持和黑色层完全一致的坐标
  int startY_Top = 80; 
  int startY_Bot = 150; 

  struct tm firstDay = timeinfo;
  firstDay.tm_mday = 1;
  mktime(&firstDay);
  int startWeekDay = firstDay.tm_wday; 

  int today = timeinfo.tm_mday;
  int slot = today + startWeekDay - 1;
  int row = slot / 7;
  int col = slot % 7;

  int rowY;
  if (row < 2) rowY = startY_Top + row * rowH;
  else         rowY = startY_Bot + (row - 2) * rowH;

  int x = calX + col * colW;
  int lineY = rowY + rowH - 4; 
  int localY = lineY - yOffset;
  
  if (localY > 0 && localY < HALF_HEIGHT) {
     Paint_DrawLine(x + 4, localY, x + colW - 4, localY, RED, DOT_PIXEL_2X2, LINE_STYLE_SOLID);
  }
}

void getWeatherOpenMeteo() {
  if (WiFi.status() == WL_CONNECTED) {
    WiFiClient client;
    HTTPClient http;
    String url = "http://api.open-meteo.com/v1/forecast?latitude=" + latitude + "&longitude=" + longitude + "&current_weather=true";
    http.begin(client, url);
    int httpCode = http.GET();
    if (httpCode > 0) {
      String payload = http.getString();
      JsonDocument doc; 
      deserializeJson(doc, payload);
      float tempFloat = doc["current_weather"]["temperature"];
      temperature = (int)tempFloat;
      int wc = doc["current_weather"]["weathercode"];
      if(wc == 0) weatherStr = "Clear";
      else if(wc <= 3) weatherStr = "Cloudy";
      else if(wc <= 48) weatherStr = "Fog";
      else if(wc <= 67) weatherStr = "Rain";
      else if(wc <= 77) weatherStr = "Snow";
      else weatherStr = "Storm";
    }
    http.end();
  }
}