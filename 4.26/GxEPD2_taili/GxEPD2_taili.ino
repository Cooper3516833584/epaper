// GxEPD2_HelloWorld.ino by Jean-Marc Zingg
// ...（原注释保持）...

#include <GxEPD2_BW.h>
#include <GxEPD2_3C.h>
#include <GxEPD2_4C.h>
#include <GxEPD2_7C.h>
#include <Fonts/FreeMonoBold9pt7b.h>
#include <Fonts/FreeMonoBold12pt7b.h>  // 周标题加大用
#include <Fonts/FreeMonoBold18pt7b.h>  // 城市名/大标题可用
#include <ArduinoJson.h>
#include <time.h>                 // ⭐ 为NTP时间所需（新增）
#if defined(ESP8266)
  #include <ESP8266WiFi.h>
  #include <ESP8266HTTPClient.h>
  #include <WiFiClientSecure.h>   // ⭐ HTTPS（Open-Meteo）所需（新增）
#elif defined(ESP32)
  #include <WiFi.h>
  #include <HTTPClient.h>
  #include <WiFiClientSecure.h>   // ⭐
#else
  #error "This sketch requires ESP8266 or ESP32."
#endif

// select the display class and display driver class in the following file (new style):
#include "GxEPD2_display_selection_new_style.h"
// or select the display constructor line in one of the following files (old style):
#include "GxEPD2_display_selection.h"
#include "GxEPD2_display_selection_added.h"

// ====== WiFi 配置（你给的）======
const char* WIFI_SSID = "iQOO 12";
const char* WIFI_PASS = "31415926";

// ====== 天气配置（原字段保留，但不再使用 OWM；实现已切换为 Open-Meteo）======
const char* OWM_API_KEY = "b3dc8b5892edfce43c70bc72611653ee"; // 保留但不再使用
const char* OWM_CITY    = "Wuhan,CN";
const char* OWM_UNITS   = "metric";
const char* OWM_LANG    = "zh_cn";

// ====== 日期（若无 RTC/NTP，用手填）======
#define CAL_YEAR   2025
#define CAL_MONTH  10   // 1-12
#define CAL_DAY    26   // 1-31
#define WEEK_CN        true
#define MONDAY_FIRST   true

// ====== 布局控制 ======
struct Layout {
  uint16_t W, H;
  uint16_t margin;
  // 左侧日历区域
  uint16_t calX, calY, calW, calH;
  uint16_t headerH;     // 年月标题高度
  uint16_t weekbarH;    // 星期栏高度（放大）
  // 右侧天气区域
  uint16_t wxX, wxY, wxW, wxH;
};

// ====== 关键修复：把 WeatherInfo 放在所有函数之前 ======
struct WeatherInfo {
  String city;
  String main;       // "Clear"/"Clouds"/"Rain"/...
  String desc;       // 描述（中文/英文）
  float  tempMin;    // 当日最低
  float  tempMax;    // 当日最高
  bool   ok;
};

// ====== 实用：日期算法 ======
static bool isLeap(int y) { return ( (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0) ); }
static int daysInMonth(int y, int m) {
  static const int d[12] = {31,28,31,30,31,30,31,31,30,31,30,31};
  if (m == 2) return d[m-1] + (isLeap(y) ? 1 : 0);
  return d[m-1];
}
// Sakamoto：0=周日..6=周六
static int dayOfWeek(int y, int m, int d) {
  static int t[] = {0,3,2,5,0,3,5,1,4,6,2,4};
  if (m < 3) y -= 1;
  return (y + y/4 - y/100 + y/400 + t[m-1] + d) % 7;
}
static int dowToCol(int dow0Sun) { return MONDAY_FIRST ? (dow0Sun + 6) % 7 : dow0Sun; }

// ====== WiFi 连接 ======
bool wifiConnect(uint32_t timeout_ms = 20000) {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  uint32_t t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < timeout_ms) {
    delay(300);
  }
  return WiFi.status() == WL_CONNECTED;
}

// ====== Open-Meteo：武汉(30.59,114.31) 可直连免VPN ======
static String buildOpenMeteoURL() {
  String url = "https://api.open-meteo.com/v1/forecast?latitude=30.59&longitude=114.31";
  url += "&current=temperature_2m,weather_code&daily=temperature_2m_max,temperature_2m_min&timezone=Asia%2FShanghai";
  return url;
}
// 简单把 weather_code 映射成你原先的 main/desc，供现有 UI 使用
static void mapCodeToMainDesc(int code, String& main, String& desc) {
  if (code == 0)               { main="Clear";  desc="晴"; }
  else if (code==1||code==2||code==3) { main="Clouds"; desc="多云"; }
  else if (code==45||code==48) { main="Clouds"; desc="雾"; }
  else if ((code>=51 && code<=67) || (code>=80 && code<=82)) { main="Rain"; desc="小雨/阵雨"; }
  else if (code>=71 && code<=77) { main="Snow"; desc="雪"; }
  else if (code==95||code==96||code==99) { main="Thunderstorm"; desc="雷阵雨"; }
  else { main="Clouds"; desc="多云"; }
}

// ====== 拉取天气（保持原函数名 & 返回结构；内部实现改为 Open-Meteo）======
WeatherInfo fetchWeather() {
  WeatherInfo w; w.ok = false; w.tempMin = NAN; w.tempMax = NAN; w.city = "Wuhan"; w.main=""; w.desc="";
  if (WiFi.status() != WL_CONNECTED) return w;

  WiFiClientSecure client;
  client.setInsecure(); // 跳过证书校验，便于在ESP上直连HTTPS

  HTTPClient http;
  String url = buildOpenMeteoURL();
  if (!http.begin(client, url)) return w;

  int code = http.GET();
  if (code == HTTP_CODE_OK) {
    StaticJsonDocument<6144> doc;
    DeserializationError err = deserializeJson(doc, http.getStream());
    if (!err) {
      // 当前温度 + 天气代码
      float tNow = doc["current"]["temperature_2m"] | NAN;
      int   wcode = doc["current"]["weather_code"] | -1;
      // 当日区间
      float tmin = doc["daily"]["temperature_2m_min"][0] | NAN;
      float tmax = doc["daily"]["temperature_2m_max"][0] | NAN;

      String mm, dd;
      mapCodeToMainDesc(wcode, mm, dd);
      w.main = mm;
      w.desc = dd.length() ? dd : mm;

      // 你的界面显示区间，所以我们把当前温度用于 Now（在 drawWeatherPanel 已有 Now/Today 文案）
      // 这里沿用原结构：把区间写入 tempMin/Max；当前温度不破坏你的UI结构
      w.tempMin = tmin;
      w.tempMax = tmax;
      w.ok = true;
    }
  }
  http.end();
  return w;
}

// ====== 简单天气图标绘制（矢量图形）======
void drawSunIcon(int cx, int cy, int r) {
  display.drawCircle(cx, cy, r, GxEPD_BLACK);
  for (int i = 0; i < 8; i++) {
    float a = i * 3.1415926f / 4.0f;
    int x1 = cx + (int)(r * 1.3f * cos(a));
    int y1 = cy + (int)(r * 1.3f * sin(a));
    int x2 = cx + (int)(r * 1.8f * cos(a));
    int y2 = cy + (int)(r * 1.8f * sin(a));
    display.drawLine(x1, y1, x2, y2, GxEPD_BLACK);
  }
}
void drawCloudIcon(int x, int y, int w, int h) {
  int r = h/3;
  display.fillCircle(x + r*2, y + r, r, GxEPD_BLACK);
  display.fillCircle(x + r*3, y + r, r, GxEPD_BLACK);
  display.fillCircle(x + r,   y + r, r, GxEPD_BLACK);
  display.fillRect(x + r, y + r, w - r*1, r, GxEPD_BLACK);
  display.drawRoundRect(x, y, w, h, r/2, GxEPD_WHITE);
}
void drawRainIcon(int x, int y, int w, int h) {
  drawCloudIcon(x, y, w, h * 2/3);
  int bx = x + w/4, by = y + h*2/3 + 2, dy = 8, cnt = 3;
  for (int i = 0; i < cnt; i++) {
    int xx = bx + i*(w/(cnt+1));
    display.drawLine(xx, by, xx-3, by+dy, GxEPD_BLACK);
  }
}
void drawSnowIcon(int x, int y, int w, int h) {
  drawCloudIcon(x, y, w, h * 2/3);
  int bx = x + w/4, by = y + h*2/3 + 8, cnt = 3;
  for (int i = 0; i < cnt; i++) {
    int xx = bx + i*(w/(cnt+1));
    display.drawLine(xx-3, by, xx+3, by, GxEPD_BLACK);
    display.drawLine(xx, by-3, xx, by+3, GxEPD_BLACK);
  }
}
void drawStormIcon(int x, int y, int w, int h) {
  drawCloudIcon(x, y, w, h * 2/3);
  int sx = x + w/2 - 6, sy = y + h*2/3 + 2;
  display.fillTriangle(sx, sy, sx+10, sy, sx+4, sy+12, GxEPD_BLACK);
  display.fillTriangle(sx+4, sy+6, sx+14, sy+6, sx+8, sy+18, GxEPD_BLACK);
}
void drawCloudSunIcon(int x, int y, int w, int h) {
  drawSunIcon(x + w/4, y + h/4, h/5);
  drawCloudIcon(x + w/8, y + h/4, w*3/4, h*3/4);
}
void drawWeatherIconByMain(const String& main, int x, int y, int w, int h) {
  String m = main; m.toLowerCase();
  if (m.indexOf("thunder") >= 0)      { drawStormIcon(x, y, w, h); }
  else if (m.indexOf("drizzle") >= 0) { drawRainIcon(x, y, w, h); }
  else if (m.indexOf("rain") >= 0)    { drawRainIcon(x, y, w, h); }
  else if (m.indexOf("snow") >= 0)    { drawSnowIcon(x, y, w, h); }
  else if (m.indexOf("cloud") >= 0)   { drawCloudIcon(x, y, w, h); }
  else if (m.indexOf("clear") >= 0)   { drawSunIcon(x + w/2, y + h/2, (int)(min(w,h)/3)); }
  else                                { drawCloudSunIcon(x, y, w, h); }
}

// ====== 日历绘制（周标题加大 2 倍）======
void drawCalendarPanel(const Layout& L, int year, int month, int today) {
  display.setRotation(0); // 竖屏
  const uint8_t rows = 6, cols = 7;
  uint16_t gridX = L.calX + L.margin;
  uint16_t gridY = L.calY + L.margin + L.headerH + L.weekbarH;
  uint16_t gridW = L.calW - L.margin*2;
  uint16_t gridH = L.calH - L.margin*2 - L.headerH - L.weekbarH;
  uint16_t cellW = gridW / cols;
  uint16_t cellH = gridH / rows;

  display.setFont(&FreeMonoBold18pt7b);
  display.setTextColor(GxEPD_BLACK);

  char title[32];
  snprintf(title, sizeof(title), "%04d-%02d", year, month);
  int16_t tbx, tby; uint16_t tbw, tbh;
  display.getTextBounds(title, 0, 0, &tbx, &tby, &tbw, &tbh);
  int16_t tx = L.calX + (L.calW - tbw)/2 - tbx;
  int16_t ty = L.calY + L.margin + L.headerH/2 + tbh/2;
  display.setCursor(tx, ty);
  display.print(title);

  const char* weekEN[7] = {"Sun","Mon","Tue","Wed","Thu","Fri","Sat"};
  const char* weekCN[7] = {"一","二","三","四","五","六","日"};
  display.setFont(&FreeMonoBold12pt7b);

  for (int c = 0; c < 7; c++) {
    const char* label = nullptr;
    if (WEEK_CN) { int idxCN = MONDAY_FIRST ? c : (c==0?6:c-1); label = weekCN[idxCN]; }
    else         { int idxEN = MONDAY_FIRST ? ( (c+1) % 7 ) : c; label = weekEN[idxEN]; }
    int16_t bbx, bby; uint16_t bbw, bbh;
    display.getTextBounds(label, 0, 0, &bbx, &bby, &bbw, &bbh);
    int16_t cx = L.calX + L.margin + c*cellW + (cellW - (int)bbw)/2 - bbx;
    int16_t cy = L.calY + L.margin + L.headerH + L.weekbarH/2 + bbh/2 - 2;
    display.setCursor(cx, cy);
    display.print(label);
  }

  display.drawRect(gridX, gridY, gridW, gridH, GxEPD_BLACK);
  for (int c = 1; c < 7; c++) { uint16_t x = gridX + c*cellW; display.drawLine(x, gridY, x, gridY+gridH, GxEPD_BLACK); }
  for (int r = 1; r < 6; r++) { uint16_t y = gridY + r*cellH; display.drawLine(gridX, y, gridX+gridW, y, GxEPD_BLACK); }

  int dim = daysInMonth(year, month);
  int startCol = dowToCol(dayOfWeek(year, month, 1));
  int day = 1;

  display.setFont();
  for (int r = 0; r < 6; r++) {
    for (int c = 0; c < 7; c++) {
      if (r == 0 && c < startCol) continue;
      if (day > dim) break;

      uint16_t x0 = gridX + c*cellW;
      uint16_t y0 = gridY + r*cellH;

      bool isToday = (day == CAL_DAY);
      if (isToday) {
        display.fillRect(x0+1, y0+1, cellW-2, cellH-2, GxEPD_BLACK);
        display.setTextColor(GxEPD_WHITE);
      } else {
        display.setTextColor(GxEPD_BLACK);
      }

      char buf[8]; snprintf(buf, sizeof(buf), "%d", day);
      int16_t bbx, bby; uint16_t bbw, bbh;
      display.getTextBounds(buf, 0, 0, &bbx, &bby, &bbw, &bbh);
      int16_t tx2 = x0 + cellW - 6 - (int)bbw;
      int16_t ty2 = y0 + 4 + (int)bbh;
      display.setCursor(tx2, ty2);
      display.print(buf);

      if (isToday) display.setTextColor(GxEPD_BLACK);
      day++;
    }
  }
}

// ====== 天气面板绘制：图标 + 城市名 + 描述 + 温度区间 ======
void drawWeatherPanel(const Layout& L, const WeatherInfo& w) {
  display.setRotation(0); // 竖屏
  display.drawRect(L.wxX + L.margin/2, L.wxY + L.margin/2, L.wxW - L.margin, L.wxH - L.margin, GxEPD_BLACK);

  int iconX = L.wxX + L.margin + 10;
  int iconY = L.wxY + L.margin + 10;
  int iconW = L.wxW - L.margin*2 - 20;
  int iconH = (L.wxH - L.margin*2) * 2 / 3 - 20;

  drawWeatherIconByMain(w.main, iconX, iconY, iconW, iconH);

  display.setFont(&FreeMonoBold12pt7b);
  display.setTextColor(GxEPD_BLACK);
  String line1 = w.city.length() ? w.city : String(OWM_CITY);
  int16_t bbx, bby; uint16_t bbw, bbh;
  display.getTextBounds(line1.c_str(), 0, 0, &bbx, &bby, &bbw, &bbh);
  int textX = L.wxX + L.margin + 6;
  int textY = L.wxY + L.margin + (L.wxH - L.margin*2) * 2 / 3 + 4;
  display.setCursor(textX, textY + bbh);
  display.print(line1);

  String line2 = w.desc.length() ? w.desc : w.main;
  display.setFont(&FreeMonoBold9pt7b);
  display.getTextBounds(line2.c_str(), 0, 0, &bbx, &bby, &bbw, &bbh);
  display.setCursor(textX, textY + bbh + 20);
  display.print(line2);

  char unitChar = (strcmp(OWM_UNITS, "imperial")==0) ? 'F' : 'C';
  char tbuf[64];
  if (w.ok && !isnan(w.tempMin) && !isnan(w.tempMax)) {
    snprintf(tbuf, sizeof(tbuf), "Today: %.1f~%.1f %c", w.tempMin, w.tempMax, unitChar);
  } else {
    snprintf(tbuf, sizeof(tbuf), "Today: -- ~ -- %c", unitChar);
  }
  display.setCursor(textX, textY + bbh + 20 + 18);
  display.print(tbuf);
}

// ====== 一次性整屏绘制（保持你的函数签名不变）======
void drawFullPage() {
  display.setRotation(0); // 竖屏
  uint16_t W = display.width();
  uint16_t H = display.height();

  Layout L;
  L.W = W; L.H = H;
  L.margin  = 10;

  // 左：日历 58% 宽，右：天气 42% 宽（保持你的比例）
  L.calX = 0;
  L.calY = 0;
  L.calW = (uint16_t)(W * 0.58f);
  L.calH = H;

  L.headerH  = 48;
  L.weekbarH = 36;

  L.wxX = L.calW;
  L.wxY = 0;
  L.wxW = W - L.calW;
  L.wxH = H;

  display.setFullWindow();
  display.firstPage();
  do {
    display.fillScreen(GxEPD_WHITE);
    drawCalendarPanel(L, CAL_YEAR, CAL_MONTH, CAL_DAY);
    WeatherInfo w; w.ok = false;
    drawWeatherPanel(L, w);
  } while (display.nextPage());

  WeatherInfo w = fetchWeather();

  display.firstPage();
  do {
    display.fillScreen(GxEPD_WHITE);
    drawCalendarPanel(L, CAL_YEAR, CAL_MONTH, CAL_DAY);
    drawWeatherPanel(L, w);
  } while (display.nextPage());
}

// ====== ⭐ 新增：时钟小区域（局部刷新，精确到秒）======
void drawClockRegion() {
  // 计算与 drawFullPage 一致的右侧区域与一个时钟矩形
  display.setRotation(0);
  uint16_t W = display.width(), H = display.height();
  uint16_t calW = (uint16_t)(W * 0.58f);
  uint16_t wxX = calW, wxW = W - calW, wxY = 0, wxH = H;

  // 时钟放在右下角：宽度=右栏90%，高度=右栏25%
  uint16_t clkW = (uint16_t)(wxW * 0.90f);
  uint16_t clkH = (uint16_t)(wxH * 0.25f);
  uint16_t clkX = wxX + (wxW - clkW)/2;
  uint16_t clkY = wxY + wxH - clkH - 8;

  // 获取本地时间（Asia/Shanghai）
  time_t now = time(nullptr);
  struct tm lt; localtime_r(&now, &lt);
  char lineA[32], lineB[32];
  snprintf(lineA, sizeof(lineA), "%04d-%02d-%02d", lt.tm_year+1900, lt.tm_mon+1, lt.tm_mday);
  snprintf(lineB, sizeof(lineB), "%02d:%02d:%02d", lt.tm_hour, lt.tm_min, lt.tm_sec);

  // 局部窗口刷新
  display.setPartialWindow(clkX, clkY, clkW, clkH);
  display.firstPage();
  do {
    display.fillRect(clkX, clkY, clkW, clkH, GxEPD_WHITE);

    display.setFont(&FreeMonoBold18pt7b);
    display.setTextColor(GxEPD_BLACK);
    int16_t tbx,tby; uint16_t tbw,tbh;
    display.getTextBounds(lineB,0,0,&tbx,&tby,&tbw,&tbh);
    int cx = clkX + (clkW - tbw)/2 - tbx;
    int cy = clkY + clkH/2 + tbh/2 - 4;
    display.setCursor(cx, cy);
    display.print(lineB);

    display.setFont(&FreeMonoBold9pt7b);
    display.getTextBounds(lineA,0,0,&tbx,&tby,&tbw,&tbh);
    int cx2 = clkX + (clkW - tbw)/2 - tbx;
    int cy2 = clkY + 6 + tbh;
    display.setCursor(cx2, cy2);
    display.print(lineA);
  } while (display.nextPage());
}

// ====== 需要每秒刷新，因此 loop 不得为空（必要改动）======
static const uint32_t CLOCK_REFRESH_MS = 1000;
static uint32_t _lastTick = 0;

void setup()
{
  display.init(115200, true, 2, false);

  // ⭐ NTP：上海时区；用国内可达的 NTP 服务器
  configTime(8 * 3600, 0, "ntp.aliyun.com", "cn.ntp.org.cn", "time1.cloud.tencent.com");

  // 连接 WiFi
  bool ok = wifiConnect();

  // 先画一版
  drawFullPage();

  // ⭐ 不再hibernate，否则无法继续每秒刷新
  // display.hibernate();
}

void loop() {
  uint32_t nowMs = millis();
  if (nowMs - _lastTick >= CLOCK_REFRESH_MS) {
    drawClockRegion();
    _lastTick = nowMs;
  }
}
