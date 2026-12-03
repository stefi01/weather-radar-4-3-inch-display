#pragma once
/*
  Shared pages for the weather radar display.
  No night sky. The radar page is the satellite with storm color on the clouds.
  Wind every 1 minute. The rest of the weather every 10 minutes.
  Downloads wait while PLACE or WIFI is open.
*/
#include <Arduino_GFX_Library.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <Preferences.h>
#include <Wire.h>
#include <TJpg_Decoder.h>
#include <esp_heap_caps.h>
#include <math.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <time.h>
#include <Update.h>
#include <esp_ota_ops.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "wx_icons.h"
#include "usa_map.h"
#include "world_map.h"

#if BOARD_FNK43
#include <SPI.h>
#include "XPT2046_Touchscreen.h"
#endif

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define PW 800
#define PH 480
#define VER "1.0"
#define MAP_W 640
#define MAP_H 280

#if BOARD_WS7
#define PREFS_NAME "radwx7"
#define TOUCH_SDA 8
#define TOUCH_SCL 9
#define TOUCH_INT 4
#define GT911_ADDR 0x5D
#define CH422_WR_SET 0x24
#define CH422_WR_IO 0x38
#define EXIO_TP_RST 1
#define EXIO_LCD_BL 2
#define EXIO_LCD_RST 3
#define EXIO_SD_CS 4
#define EXIO_USB_SEL 5
#define GH_USER "stefi01"
#define GH_REPO "weather-radar-7-inch-display"
#define GH_BIN "radar_7in.bin"
#elif BOARD_FNK43
#define PREFS_NAME "radwx43"
#define GH_USER "stefi01"
#define GH_REPO "weather-radar-4-3-inch-display"
#define GH_BIN "radar_43.bin"
#define LCD_W 480
#define LCD_H 272
#define GFX_BL 2
#define PIN_DE 40
#define PIN_VSYNC 41
#define PIN_HSYNC 39
#define PIN_PCLK 42
#define TOUCH_SCK 12
#define TOUCH_MISO 13
#define TOUCH_MOSI 11
#define TOUCH_CS 38
#define TOUCH_IRQ 18
#else
#error pick a board
#endif

enum {
  PG_NOW = 0, PG_HOURS, PG_WEEK, PG_RADAR, PG_MORE,
  PG_ALERTS, PG_QUAKES, PG_TIDES, PG_SUN, PG_PLACE, PG_WIFI, PG_SET,
  PG_QUSA, PG_QWORLD, PG_QFACT, PG_TODAY, PG_WIND, PG_HUM, PG_MOON, PG_UPDATES
};
enum { NET_NONE = 0, NET_WIND, NET_PACK, NET_MAP, NET_ALERT, NET_QUAKE, NET_TIDE, NET_FIND, NET_OTA };

struct Hit { char label[40]; float lat, lon; };
struct AlertItem { char event[40]; char ends[28]; char head[72]; };
struct QuakeItem {
  char place[48];
  char status[16];
  char magType[8];
  char alert[12];
  float mag, lat, lon, depth;
  int felt, nst;
  time_t when;
  bool tsunami;
};
struct QDot { int x, y, i; };
struct TideItem { char line[40]; };
struct City { const char *name; float lat, lon; };
struct ZoneRow { const char *iana; const char *posix; };

static const City CITIES[] = {
  {"Seattle", 47.61f, -122.33f}, {"Portland", 45.52f, -122.68f}, {"Boise", 43.62f, -116.21f},
  {"San Francisco", 37.77f, -122.42f}, {"Sacramento", 38.58f, -121.49f}, {"Los Angeles", 34.05f, -118.24f},
  {"San Diego", 32.72f, -117.16f}, {"Las Vegas", 36.17f, -115.14f}, {"Phoenix", 33.45f, -112.07f},
  {"Salt Lake", 40.76f, -111.89f}, {"Denver", 39.74f, -104.99f}, {"Albuquerque", 35.08f, -106.65f},
  {"Dallas", 32.78f, -96.80f}, {"Houston", 29.76f, -95.37f}, {"Austin", 30.27f, -97.74f},
  {"San Antonio", 29.42f, -98.49f}, {"Oklahoma City", 35.47f, -97.52f}, {"Kansas City", 39.10f, -94.58f},
  {"Minneapolis", 44.98f, -93.27f}, {"Chicago", 41.88f, -87.63f}, {"Milwaukee", 43.04f, -87.91f},
  {"Detroit", 42.33f, -83.05f}, {"Indianapolis", 39.77f, -86.16f}, {"Nashville", 36.16f, -86.78f},
  {"Atlanta", 33.75f, -84.39f}, {"Miami", 25.76f, -80.19f}, {"Tampa", 27.95f, -82.46f},
  {"Charlotte", 35.23f, -80.84f}, {"Washington", 38.91f, -77.04f}, {"Baltimore", 39.29f, -76.61f},
  {"Philadelphia", 39.95f, -75.17f}, {"New York", 40.71f, -74.01f}, {"Boston", 42.36f, -71.06f},
  {"Pittsburgh", 40.44f, -79.99f}, {"St Louis", 38.63f, -90.20f}, {"New Orleans", 29.95f, -90.07f},
  {"Honolulu", 21.31f, -157.86f}, {"Anchorage", 61.22f, -149.90f},
  {"London", 51.51f, -0.13f}, {"Paris", 48.86f, 2.35f}, {"Madrid", 40.42f, -3.70f},
  {"Berlin", 52.52f, 13.41f}, {"Rome", 41.90f, 12.50f}, {"Tokyo", 35.68f, 139.69f},
  {"Sydney", -33.87f, 151.21f}, {"Toronto", 43.65f, -79.38f}, {"Vancouver", 49.28f, -123.12f},
  {"Mexico City", 19.43f, -99.13f}
};
static const ZoneRow ZONES[] = {
  {"America/New_York", "EST5EDT,M3.2.0,M11.1.0"},
  {"America/Detroit", "EST5EDT,M3.2.0,M11.1.0"},
  {"America/Indiana/Indianapolis", "EST5EDT,M3.2.0,M11.1.0"},
  {"America/Chicago", "CST6CDT,M3.2.0,M11.1.0"},
  {"America/Denver", "MST7MDT,M3.2.0,M11.1.0"},
  {"America/Phoenix", "MST7"},
  {"America/Los_Angeles", "PST8PDT,M3.2.0,M11.1.0"},
  {"America/Anchorage", "AKST9AKDT,M3.2.0,M11.1.0"},
  {"Pacific/Honolulu", "HST10"},
  {"America/Puerto_Rico", "AST4"}
};
static const char *MON[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
static const char *WDAY[] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};

#if BOARD_FNK43
class SkyGfx {
 public:
  Arduino_RGB_Display *panel = nullptr;
  int sx(int v) const { return (int)((int32_t)v * LCD_W / PW); }
  int sy(int v) const { return (int)((int32_t)v * LCD_H / PH); }
  int sw(int v) const { int n = sx(v); return v > 0 && n < 1 ? 1 : n; }
  int sh(int v) const { int n = sy(v); return v > 0 && n < 1 ? 1 : n; }
  void fillScreen(uint16_t c) { if (panel) panel->fillScreen(c); }
  void fillRect(int x, int y, int w, int h, uint16_t c) { if (panel) panel->fillRect(sx(x), sy(y), sw(w), sh(h), c); }
  void fillRoundRect(int x, int y, int w, int h, int r, uint16_t c) { if (panel) panel->fillRoundRect(sx(x), sy(y), sw(w), sh(h), sh(r), c); }
  void drawRoundRect(int x, int y, int w, int h, int r, uint16_t c) { if (panel) panel->drawRoundRect(sx(x), sy(y), sw(w), sh(h), sh(r), c); }
  void fillCircle(int x, int y, int r, uint16_t c) { if (panel) panel->fillCircle(sx(x), sy(y), sh(r), c); }
  void drawCircle(int x, int y, int r, uint16_t c) { if (panel) panel->drawCircle(sx(x), sy(y), sh(r), c); }
  void drawFastHLine(int x, int y, int w, uint16_t c) { if (panel) panel->drawFastHLine(sx(x), sy(y), sw(w), c); }
  void drawFastVLine(int x, int y, int h, uint16_t c) { if (panel) panel->drawFastVLine(sx(x), sy(y), sh(h), c); }
  void drawLine(int x0, int y0, int x1, int y1, uint16_t c) { if (panel) panel->drawLine(sx(x0), sy(y0), sx(x1), sy(y1), c); }
  void drawPixel(int x, int y, uint16_t c) { if (panel) panel->drawPixel(sx(x), sy(y), c); }
  void drawRect(int x, int y, int w, int h, uint16_t c) { if (panel) panel->drawRect(sx(x), sy(y), sw(w), sh(h), c); }
  void setCursor(int x, int y) { if (panel) panel->setCursor(sx(x), sy(y)); }
  void setTextColor(uint16_t c) { if (panel) panel->setTextColor(c); }
  void setTextColor(uint16_t c, uint16_t bg) { if (panel) panel->setTextColor(c, bg); }
  void setTextSize(uint8_t n) {
    if (!panel) return;
    int s = ((int)n * LCD_H + (PH / 2)) / PH;
    if (s < 1) s = 1;
    panel->setTextSize((uint8_t)s);
  }
  void setTextWrap(bool wrap) { if (panel) panel->setTextWrap(wrap); }
  void getTextBounds(const char *s, int16_t x, int16_t y, int16_t *x1, int16_t *y1, uint16_t *w, uint16_t *h) {
    if (!panel) return;
    panel->getTextBounds(s, x, y, x1, y1, w, h);
    if (w) *w = (uint16_t)((int32_t)*w * PW / LCD_W);
    if (h) *h = (uint16_t)((int32_t)*h * PH / LCD_H);
  }
  void print(const char *s) { if (panel && s) panel->print(s); }
  void print(int v) { if (panel) panel->print(v); }
  void draw16bitRGBBitmap(int x, int y, uint16_t *src, int w, int h) {
    if (!panel || !src || w <= 0 || h <= 0) return;
    int x0 = sx(x), y0 = sy(y);
    int dw = sx(x + w) - x0, dh = sy(y + h) - y0;
    if (dw < 1) dw = 1;
    if (dh < 1) dh = 1;
    if (dw > LCD_W) dw = LCD_W;
    static uint16_t line[LCD_W];
    for (int row = 0; row < dh; row++) {
      int srcY = (int)((int32_t)row * h / dh);
      if (srcY >= h) srcY = h - 1;
      const uint16_t *srow = src + (size_t)srcY * (size_t)w;
      for (int col = 0; col < dw; col++) {
        int srcX = (int)((int32_t)col * w / dw);
        if (srcX >= w) srcX = w - 1;
        line[col] = srow[srcX];
      }
      int dy = y0 + row;
      if ((unsigned)dy >= (unsigned)LCD_H) continue;
      panel->draw16bitRGBBitmap(x0 < 0 ? 0 : x0, dy, line, dw, 1);
    }
  }
};
static SkyGfx skyGfx;
static SkyGfx *gfx = &skyGfx;
static Arduino_ESP32RGBPanel *rgbBus = nullptr;
static Arduino_RGB_Display *panel = nullptr;
static XPT2046_Touchscreen ts(TOUCH_CS, TOUCH_IRQ);
#else
static Arduino_ESP32RGBPanel *rgbBus = nullptr;
static Arduino_RGB_Display *gfx = nullptr;
static uint8_t ch422Io = 0;
static SemaphoreHandle_t i2cLock = nullptr;
struct I2cHold {
  I2cHold() { if (i2cLock) xSemaphoreTake(i2cLock, portMAX_DELAY); }
  ~I2cHold() { if (i2cLock) xSemaphoreGive(i2cLock); }
};
#endif

static Preferences prefs;
static uint16_t COL_BG, COL_DIM, COL_MID, COL_HOT, COL_TXT, COL_AMB, COL_UP, COL_CARD, COL_RIM, COL_DOCK;

static int page = PG_NOW;
static int blLevel = 2;
static bool useC = false;
static bool hour24 = false;
static bool stormOn = true;
static bool showTide = false;
static bool wifiOk = false;
static bool placeSet = false;
static float placeLat = 0, placeLon = 0;
static char placeName[32] = "";
static char placeTz[48] = "";
static char wifiSsid[32] = "";
static char wifiPass[40] = "";
static char editBuf[40] = "";
static bool editShift = false;
static int editWhich = 0;
static Hit hits[4];
static int nHits = 0;
static char placeMsg[24] = "";
static int nScan = 0;
static char scanSsid[8][32];
static bool scanBusy = false;
static bool scanWas = false;

static bool wxOk = false;
static bool windSeen = false;
static int wxCode = 0, wxWind = 0, wxDir = 0, wxTemp = 0, wxFeel = 0, wxRh = 0, wxUv = 0;
static int dayHi[7], dayLo[7], dayPop[7], dayCode[7];
static int nDays = 0;
static int hourT[24], hourP[24], hourC[24];
static int nHours = 0;
static int sunRiseMin = -1;
static int sunSetMin = -1;
static char weekLine[140] = "";
static int shownMin = -1;
static int seenDay = -1;

static AlertItem alerts[4];
static int nAlerts = 0;
static char alertMute[40] = "";
static bool alertLive = false;

static QuakeItem quakes[6];
static int nQuakes = 0;
static QuakeItem worldQ[16];
static int nWorld = 0;
static QDot qDots[32];
static int nQDots = 0;
static int qPick = -1;
static time_t quakeMuteWhen = 0;
static int backTo = PG_NOW;
static bool keepBack = false;
static uint32_t bootReady = 0;
static uint16_t *usaFb = nullptr;
static uint16_t *worldFb = nullptr;

static TideItem tides[4];
static int nTides = 0;
static char tideId[16] = "";
static char tideName[28] = "";
static float tideBestKm = 99999.0f;

static char packStore[28000];
static char *packBuf = packStore;
static uint16_t *mapFb = nullptr;
static bool mapOk = false;
static int mapStamp = 0;
static float mapWest = 0, mapEast = 0, mapSouth = 0, mapNorth = 0;

static volatile int netJob = 0, netPend = 0, netDoneJob = 0;
static volatile bool netBusy = false, netDone = false;
static volatile bool jpgBusy = false;
static char otaMsg[48] = "";
static char otaLatest[12] = "";
static bool otaNewer = false;
static volatile bool otaBusy = false;
static volatile int otaKind = 0;
static volatile int otaPct = -1;
static uint32_t lastOtaDraw = 0;
static uint32_t lastWind = 0, lastPack = 0, lastMap = 0, lastAlert = 0, lastQuake = 0, lastTide = 0, lastTz = 0;
static uint32_t packTry = 0;
static bool pageBoot = false;
static int mapDraws = 0;
static bool touchDown = false;
static uint32_t lastTap = 0;

static uint16_t shade565(uint16_t c) {
  int n = blLevel <= 0 ? 5 : (blLevel == 1 ? 6 : 8);
  if (n >= 8) return c;
  int r = ((c >> 11) & 31) * n / 8;
  int g = ((c >> 5) & 63) * n / 8;
  int b = (c & 31) * n / 8;
  return (uint16_t)((r << 11) | (g << 5) | b);
}
static uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) {
  return shade565((uint16_t)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)));
}
static void cols() {
  COL_BG = rgb(6, 10, 22);
  COL_DIM = rgb(14, 28, 48);
  COL_MID = rgb(154, 186, 214);
  COL_HOT = rgb(255, 186, 48);
  COL_TXT = rgb(244, 248, 252);
  COL_AMB = rgb(255, 112, 64);
  COL_UP = rgb(72, 214, 150);
  COL_CARD = rgb(16, 32, 58);
  COL_RIM = rgb(64, 112, 160);
  COL_DOCK = rgb(4, 8, 16);
}
static void centre(const char *s, int cx, int y) {
  int16_t x1, y1; uint16_t w, h;
  gfx->getTextBounds(s, 0, 0, &x1, &y1, &w, &h);
  gfx->setCursor(cx - (int)w / 2, y);
  gfx->print(s);
}
static bool hit(int x, int y, int x0, int y0, int x1, int y1) {
  return x >= x0 && x <= x1 && y >= y0 && y <= y1;
}
static bool liveClock(time_t *out) {
  time_t now = time(nullptr);
  if (now < 1700000000) return false;
  if (out) *out = now;
  return true;
}
static void applyPlaceTz() {
  if (!placeTz[0]) return;
  setenv("TZ", placeTz, 1);
  tzset();
}
static int showDeg(int f) {
  if (!useC) return f;
  float c = (f - 32) * 5.0f / 9.0f;
  return (int)(c >= 0 ? c + 0.5f : c - 0.5f);
}
static const char *degUnit() { return useC ? "C" : "F"; }
static const char *dirWord(int deg) {
  static const char *d[] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"};
  int i = ((deg + 22) / 45) & 7;
  return d[i];
}
static const char *fromWord(int deg) {
  static const char *d[] = {"the north", "the northeast", "the east", "the southeast",
                            "the south", "the southwest", "the west", "the northwest"};
  int i = ((deg + 22) / 45) & 7;
  return d[i];
}
static const char *wxWord(int code) {
  if (code == 0) return "Clear";
  if (code == 1) return "Mainly clear";
  if (code == 2) return "Partly cloudy";
  if (code == 3) return "Cloudy";
  if (code == 45 || code == 48) return "Fog";
  if (code >= 51 && code <= 57) return "Drizzle";
  if (code >= 61 && code <= 67) return "Rain";
  if (code >= 71 && code <= 77) return "Snow";
  if (code == 80 || code == 81) return "Showers";
  if (code == 82) return "Heavy showers";
  if (code >= 85 && code <= 86) return "Snow showers";
  if (code >= 95) return "Thunder";
  return "Cloudy";
}
static const uint16_t *iconFor(int code) {
  if (code <= 1) return ICON_SUN;
  if (code == 2) return ICON_PARTLY;
  if (code == 3 || code == 45 || code == 48) return code >= 45 ? ICON_FOG : ICON_CLOUD;
  if (code >= 95) return ICON_THUNDER;
  if (code >= 85) return ICON_SNOW;
  if (code >= 80) return ICON_SHOWERS;
  if (code >= 71) return ICON_SNOW;
  if (code >= 61) return ICON_RAIN;
  if (code >= 51) return ICON_SHOWERS;
  return ICON_CLOUD;
}
static void blitIcon(int x, int y, const uint16_t *src) {
  for (int j = 0; j < WX_ICON; j++) {
    for (int i = 0; i < WX_ICON; i++) {
      uint16_t c = pgm_read_word(&src[j * WX_ICON + i]);
      if (!c) continue;
      gfx->drawPixel(x + i, y + j, shade565(c));
    }
  }
}
static float moonFrac(time_t now) {
  double days = (double)(now - 947182440LL) / 86400.0;
  double f = fmod(days, 29.53058867);
  if (f < 0) f += 29.53058867;
  return (float)(f / 29.53058867);
}
static int moonPct(time_t now) {
  double f = moonFrac(now);
  int pct = (int)((1.0 - cos(f * 2.0 * M_PI)) * 50.0 + 0.5);
  if (pct < 0) pct = 0;
  if (pct > 100) pct = 100;
  return pct;
}
static bool holdPage() { return page == PG_WIFI || page == PG_PLACE || page == PG_UPDATES; }

static void savePrefs() {
  prefs.begin(PREFS_NAME, false);
  prefs.putString("ssid", wifiSsid);
  prefs.putString("pass", wifiPass);
  prefs.putBool("set", placeSet);
  prefs.putFloat("lat", placeLat);
  prefs.putFloat("lon", placeLon);
  prefs.putString("name", placeName);
  prefs.putString("tz", placeTz);
  prefs.putInt("bl", blLevel);
  prefs.putBool("c", useC);
  prefs.putBool("h24", hour24);
  prefs.putBool("storm", stormOn);
  prefs.putBool("tide", showTide);
  prefs.putString("tid", tideId);
  prefs.putString("mute", alertMute);
  prefs.putULong("qmute", (uint32_t)quakeMuteWhen);
  prefs.end();
}
static void loadPrefs() {
  prefs.begin(PREFS_NAME, true);
  strlcpy(wifiSsid, prefs.getString("ssid", "").c_str(), sizeof(wifiSsid));
  strlcpy(wifiPass, prefs.getString("pass", "").c_str(), sizeof(wifiPass));
  placeSet = prefs.getBool("set", false);
  placeLat = prefs.getFloat("lat", 0);
  placeLon = prefs.getFloat("lon", 0);
  strlcpy(placeName, prefs.getString("name", "").c_str(), sizeof(placeName));
  strlcpy(placeTz, prefs.getString("tz", "").c_str(), sizeof(placeTz));
  blLevel = prefs.getInt("bl", 2);
  useC = prefs.getBool("c", false);
  hour24 = prefs.getBool("h24", false);
  stormOn = prefs.getBool("storm", true);
  showTide = prefs.getBool("tide", false);
  strlcpy(tideId, prefs.getString("tid", "").c_str(), sizeof(tideId));
  strlcpy(alertMute, prefs.getString("mute", "").c_str(), sizeof(alertMute));
  quakeMuteWhen = (time_t)prefs.getULong("qmute", 0);
  prefs.end();
  if (blLevel < 0) blLevel = 0;
  if (blLevel > 2) blLevel = 2;
}

#if BOARD_WS7
static void ch422Write(uint8_t addr, uint8_t val) {
  I2cHold hold;
  Wire.beginTransmission(addr);
  Wire.write(val);
  Wire.endTransmission();
}
static void ch422Bit(int bit, bool on) {
  I2cHold hold;
  if (on) ch422Io |= (uint8_t)(1u << bit);
  else ch422Io &= (uint8_t)~(1u << bit);
  Wire.beginTransmission(CH422_WR_IO);
  Wire.write(ch422Io);
  Wire.endTransmission();
}
static void lcdResetPulse() {
  ch422Bit(EXIO_LCD_RST, false);
  delay(20);
  ch422Bit(EXIO_LCD_RST, true);
  delay(120);
}
static void boardIoBegin() {
  if (!i2cLock) i2cLock = xSemaphoreCreateMutex();
  Wire.begin(TOUCH_SDA, TOUCH_SCL);
  ch422Write(CH422_WR_SET, 0x01);
  delay(2);
  ch422Io = (uint8_t)((1u << EXIO_TP_RST) | (1u << EXIO_LCD_RST) | (1u << EXIO_SD_CS) | (1u << EXIO_LCD_BL));
  ch422Write(CH422_WR_IO, ch422Io);
  pinMode(TOUCH_INT, OUTPUT);
  digitalWrite(TOUCH_INT, LOW);
  ch422Bit(EXIO_TP_RST, false);
  delay(10);
  ch422Bit(EXIO_TP_RST, true);
  delay(50);
  pinMode(TOUCH_INT, INPUT);
  lcdResetPulse();
  lcdResetPulse();
  ch422Bit(EXIO_LCD_BL, true);
}
static void afterJoin() {
  lcdResetPulse();
  lcdResetPulse();
  ch422Bit(EXIO_LCD_BL, true);
}
static int readTouch(int *x, int *y) {
  I2cHold hold;
  Wire.beginTransmission(GT911_ADDR);
  Wire.write(0x81);
  Wire.write(0x4E);
  if (Wire.endTransmission(false) != 0) return 0;
  if (Wire.requestFrom((uint8_t)GT911_ADDR, (uint8_t)1) != 1) return 0;
  uint8_t st = Wire.read();
  if ((st & 0x80) == 0) return 0;
  int n = st & 0x0F;
  if (n == 0) {
    Wire.beginTransmission(GT911_ADDR);
    Wire.write(0x81); Wire.write(0x4E); Wire.write(0);
    Wire.endTransmission();
    return 0;
  }
  Wire.beginTransmission(GT911_ADDR);
  Wire.write(0x81); Wire.write(0x50);
  if (Wire.endTransmission(false) != 0) return 0;
  if (Wire.requestFrom((uint8_t)GT911_ADDR, (uint8_t)8) != 8) return 0;
  uint8_t p[8];
  for (int i = 0; i < 8; i++) p[i] = Wire.read();
  Wire.beginTransmission(GT911_ADDR);
  Wire.write(0x81); Wire.write(0x4E); Wire.write(0);
  Wire.endTransmission();
  *x = constrain(p[0] | (p[1] << 8), 0, PW - 1);
  *y = constrain(p[2] | (p[3] << 8), 0, PH - 1);
  return 1;
}
#else
static void afterJoin() {
  if (rgbBus) rgbBus->restartPanel();
  if (rgbBus) rgbBus->restartPanel();
  digitalWrite(GFX_BL, HIGH);
}
static void settleOnce() {
  if (pageBoot) return;
  pageBoot = true;
  if (rgbBus) rgbBus->restartPanel();
}
static int readTouch(int *x, int *y) {
  if (!ts.touched()) return 0;
  TS_Point a = ts.getPoint();
  delay(4);
  if (!ts.touched()) return 0;
  TS_Point b = ts.getPoint();
  if (abs(a.x - b.x) > 20 || abs(a.y - b.y) > 20) return 0;
  int px = map(((int)a.x + (int)b.x) / 2, 3800, 170, 0, LCD_W - 1);
  int py = map(((int)a.y + (int)b.y) / 2, 250, 3800, 0, LCD_H - 1);
  px = LCD_W - 1 - px;
  py = LCD_H - 1 - py;
  *x = constrain((int)((int32_t)px * PW / LCD_W), 0, PW - 1);
  *y = constrain((int)((int32_t)py * PH / LCD_H), 0, PH - 1);
  return 1;
}
#endif

static void *psGap(size_t n) {
  size_t bytes = (n + 63u) & ~63u;
  bytes += 1024;
  void *p = heap_caps_aligned_alloc(64, bytes, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  if (!p) p = ps_malloc(bytes);
  return p;
}
static void *ramSplit(size_t n) {
  size_t bytes = (n + 63u) & ~63u;
  bytes += 1024;
  void *p = heap_caps_aligned_alloc(64, bytes, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  if (!p) p = malloc(bytes);
  return p;
}
static bool ensurePack() { return packBuf != nullptr; }
static char windStore[4096];
static int readChunked(WiFiClient *s, char *buf, int cap, uint32_t timeoutMs) {
  int got = 0;
  uint32_t t0 = millis();
  while (got < cap - 1 && millis() - t0 < timeoutMs) {
    int n = s->available();
    if (n > 0) {
      if (n > 1024) n = 1024;
      if (got + n > cap - 1) n = cap - 1 - got;
      int r = s->readBytes(buf + got, n);
      if (r <= 0) break;
      got += r;
      delay(3);
      continue;
    }
    if (!s->connected()) break;
    delay(2);
  }
  buf[got] = 0;
  return got;
}
static void noteHttp(HTTPClient &http) {
  http.setTimeout(12000);
  http.setConnectTimeout(4000);
  http.setReuse(false);
  http.addHeader("User-Agent", "radar-wx/1.0");
  http.addHeader("Accept", "application/json");
}
static bool httpGet(const char *url, char *buf, int cap, bool secure) {
  if (WiFi.status() != WL_CONNECTED || !buf || cap < 8) return false;
  HTTPClient http;
  bool ok = false;
  int code = -1;
  if (secure) {
    WiFiClientSecure cli;
    cli.setInsecure();
    noteHttp(http);
    if (!http.begin(cli, url)) return false;
    code = http.GET();
    if (code == 200) ok = readChunked(http.getStreamPtr(), buf, cap, 12000) > 20;
    http.end();
    cli.stop();
  } else {
    WiFiClient cli;
    noteHttp(http);
    if (!http.begin(cli, url)) return false;
    code = http.GET();
    if (code == 200) ok = readChunked(http.getStreamPtr(), buf, cap, 12000) > 20;
    http.end();
    cli.stop();
  }
  return ok;
}
static bool jsonNum(const char *s, const char *key, float *out) {
  const char *p = strstr(s, key);
  if (!p) return false;
  p += strlen(key);
  while (*p == ' ' || *p == ':') p++;
  *out = (float)atof(p);
  return true;
}
static int readNums(const char *s, const char *key, float *dst, int maxn) {
  const char *p = strstr(s, key);
  if (!p) return 0;
  p = strchr(p, '[');
  if (!p) return 0;
  p++;
  int n = 0;
  while (n < maxn && *p && *p != ']') {
    while (*p && *p != '-' && (*p < '0' || *p > '9') && *p != ']') p++;
    if (!*p || *p == ']') break;
    dst[n++] = (float)atof(p);
    while (*p && *p != ',' && *p != ']') p++;
    if (*p == ',') p++;
  }
  return n;
}
static bool copyQuoted(const char *p, char *out, int n) {
  if (*p == '"') p++;
  int i = 0;
  while (*p && *p != '"' && i < n - 1) {
    if (*p == '\\' && p[1]) p++;
    out[i++] = *p++;
  }
  out[i] = 0;
  return i > 0;
}
static void adoptZone(const char *iana, int offsetSec) {
  char next[56];
  next[0] = 0;
  if (iana && iana[0]) {
    for (unsigned i = 0; i < sizeof(ZONES) / sizeof(ZONES[0]); i++) {
      if (!strcmp(ZONES[i].iana, iana)) {
        strlcpy(next, ZONES[i].posix, sizeof(next));
        break;
      }
    }
  }
  if (!next[0]) {
    int west = -offsetSec;
    int neg = west < 0;
    int a = neg ? -west : west;
    int h = a / 3600;
    int m = (a % 3600) / 60;
    if (m) snprintf(next, sizeof(next), "XXX%d:%02d", neg ? -h : h, m);
    else snprintf(next, sizeof(next), "XXX%d", neg ? -h : h);
  }
  if (strcmp(next, placeTz)) {
    strlcpy(placeTz, next, sizeof(placeTz));
    applyPlaceTz();
    savePrefs();
  } else applyPlaceTz();
}
static int isoMin(const char *iso) {
  const char *t = iso ? strchr(iso, 'T') : nullptr;
  int h = 0, m = 0;
  if (!t || sscanf(t + 1, "%d:%d", &h, &m) < 2) return -1;
  if (h < 0 || h > 23 || m < 0 || m > 59) return -1;
  return h * 60 + m;
}
static void fmtClock(char *out, int n, int mins) {
  if (mins < 0) {
    strlcpy(out, "--", n);
    return;
  }
  int h = mins / 60;
  int m = mins % 60;
  if (hour24) snprintf(out, n, "%02d:%02d", h, m);
  else {
    int hr = h % 12;
    if (!hr) hr = 12;
    snprintf(out, n, "%d:%02d %s", hr, m, h >= 12 ? "PM" : "AM");
  }
}

static void pullWind() {
  if (!placeSet) return;
  char url[240];
  snprintf(url, sizeof(url),
           "https://api.open-meteo.com/v1/forecast?latitude=%.4f&longitude=%.4f"
           "&current=wind_speed_10m,wind_direction_10m&wind_speed_unit=mph&timezone=auto",
           placeLat, placeLon);
  if (!httpGet(url, windStore, sizeof(windStore), true)) return;
  float w = 0, d = 0;
  if (!jsonNum(windStore, "\"wind_speed_10m\":", &w)) return;
  jsonNum(windStore, "\"wind_direction_10m\":", &d);
  wxWind = (int)(w + 0.5f);
  wxDir = (int)(d + 0.5f);
  windSeen = true;
}
static bool nameIsZip(const char *s) {
  if (!s || !s[0]) return false;
  for (int i = 0; s[i]; i++) if (s[i] < '0' || s[i] > '9') return false;
  return true;
}
static void placeCity(const char *display, char *out, int n) {
  char buf[120];
  strlcpy(buf, display, sizeof(buf));
  char *comma = strchr(buf, ',');
  bool zip = comma != nullptr;
  for (char *p = buf; zip && p != comma; p++) if (*p < '0' || *p > '9') zip = false;
  if (zip) {
    char *city = comma + 1;
    while (*city == ' ') city++;
    char *cut = strchr(city, ',');
    if (cut) *cut = 0;
    strlcpy(out, city, n);
    return;
  }
  if (comma) *comma = 0;
  strlcpy(out, buf, n);
}
static bool cityTried = false;
static void pullCity() {
  if (cityTried || !placeSet || !nameIsZip(placeName)) return;
  cityTried = true;
  char url[180];
  snprintf(url, sizeof(url),
           "https://nominatim.openstreetmap.org/reverse?lat=%.5f&lon=%.5f&format=json&zoom=12",
           placeLat, placeLon);
  if (!httpGet(url, packBuf, 8000, true)) return;
  const char *keys[] = {"\"city\":\"", "\"town\":\"", "\"village\":\"", "\"hamlet\":\""};
  for (int i = 0; i < 4; i++) {
    const char *p = strstr(packBuf, keys[i]);
    if (!p) continue;
    char city[32];
    if (!copyQuoted(p + strlen(keys[i]), city, sizeof(city))) continue;
    if (!city[0] || nameIsZip(city)) continue;
    strlcpy(placeName, city, sizeof(placeName));
    savePrefs();
    return;
  }
}
static void pullPack() {
  if (!ensurePack() || !placeSet) return;
  pullCity();
  char url[520];
  snprintf(url, sizeof(url),
           "https://api.open-meteo.com/v1/forecast?latitude=%.4f&longitude=%.4f"
           "&current=temperature_2m,apparent_temperature,relative_humidity_2m,weather_code,"
           "wind_speed_10m,wind_direction_10m,uv_index"
           "&hourly=temperature_2m,precipitation_probability,weather_code"
           "&daily=weather_code,temperature_2m_max,temperature_2m_min,precipitation_probability_max,sunrise,sunset"
           "&temperature_unit=fahrenheit&wind_speed_unit=mph&timezone=auto&forecast_days=7&forecast_hours=24",
           placeLat, placeLon);
  if (!httpGet(url, packBuf, 27000, true)) return;
  char iana[48];
  iana[0] = 0;
  const char *tz = strstr(packBuf, "\"timezone\":\"");
  if (tz) copyQuoted(tz + 11, iana, sizeof(iana));
  float off = 0;
  jsonNum(packBuf, "\"utc_offset_seconds\":", &off);
  adoptZone(iana, (int)off);
  const char *cur = strstr(packBuf, "\"current\":");
  if (!cur) return;
  float code = 0, wind = 0, wdir = 0, temp = 0, feel = 0, rh = 0, uv = 0;
  jsonNum(cur, "\"weather_code\":", &code);
  jsonNum(cur, "\"wind_speed_10m\":", &wind);
  jsonNum(cur, "\"wind_direction_10m\":", &wdir);
  jsonNum(cur, "\"temperature_2m\":", &temp);
  jsonNum(cur, "\"apparent_temperature\":", &feel);
  jsonNum(cur, "\"relative_humidity_2m\":", &rh);
  jsonNum(cur, "\"uv_index\":", &uv);
  wxCode = (int)code;
  wxWind = (int)(wind + 0.5f);
  wxDir = (int)(wdir + 0.5f);
  wxTemp = (int)(temp + (temp >= 0 ? 0.5f : -0.5f));
  wxFeel = (int)(feel + (feel >= 0 ? 0.5f : -0.5f));
  wxRh = (int)(rh + 0.5f);
  wxUv = (int)(uv + 0.5f);
  wxOk = true;
  const char *hourly = strstr(packBuf, "\"hourly\":");
  const char *daily = strstr(packBuf, "\"daily\":");
  float tmp[24];
  nHours = 0;
  if (hourly) {
    int nt = readNums(hourly, "\"temperature_2m\":", tmp, 24);
    float pop[24], cd[24];
    int np = readNums(hourly, "\"precipitation_probability\":", pop, 24);
    int nc = readNums(hourly, "\"weather_code\":", cd, 24);
    nHours = nt;
    for (int i = 0; i < nHours; i++) {
      hourT[i] = (int)(tmp[i] + (tmp[i] >= 0 ? 0.5f : -0.5f));
      hourP[i] = (i < np) ? (int)(pop[i] + 0.5f) : 0;
      hourC[i] = (i < nc) ? (int)cd[i] : wxCode;
    }
  }
  nDays = 0;
  sunRiseMin = sunSetMin = -1;
  if (daily) {
    float hi[7], lo[7], pop[7], cd[7];
    int nh = readNums(daily, "\"temperature_2m_max\":", hi, 7);
    int nl = readNums(daily, "\"temperature_2m_min\":", lo, 7);
    int np = readNums(daily, "\"precipitation_probability_max\":", pop, 7);
    int nc = readNums(daily, "\"weather_code\":", cd, 7);
    nDays = nh < nl ? nh : nl;
    for (int i = 0; i < nDays; i++) {
      dayHi[i] = (int)(hi[i] + 0.5f);
      dayLo[i] = (int)(lo[i] + (lo[i] >= 0 ? 0.5f : -0.5f));
      dayPop[i] = (i < np) ? (int)(pop[i] + 0.5f) : 0;
      dayCode[i] = (i < nc) ? (int)cd[i] : 0;
    }
    const char *su = strstr(daily, "\"sunrise\":[\"");
    const char *sd = strstr(daily, "\"sunset\":[\"");
    if (su) sunRiseMin = isoMin(su + 11);
    if (sd) sunSetMin = isoMin(sd + 10);
  }
  weekLine[0] = 0;
  if (placeLat > 18 && placeLat < 72 && placeLon < -60 && placeLon > -170) {
    snprintf(url, sizeof(url), "https://api.weather.gov/points/%.4f,%.4f", placeLat, placeLon);
    if (httpGet(url, packBuf, 8000, true)) {
      const char *fu = strstr(packBuf, "\"forecast\":\"");
      if (fu) {
        char furl[180];
        copyQuoted(fu + 11, furl, sizeof(furl));
        if (httpGet(furl, packBuf, 20000, true)) {
          const char *df = strstr(packBuf, "\"detailedForecast\":\"");
          if (df) {
            copyQuoted(df + 20, weekLine, sizeof(weekLine));
            if (strlen(weekLine) > 90) weekLine[90] = 0;
          }
        }
      }
    }
  }
  if (!weekLine[0] && nDays) snprintf(weekLine, sizeof(weekLine), "%s", wxWord(dayCode[0]));
}
static void pullAlerts() {
  if (!ensurePack() || !placeSet) return;
  char url[120];
  snprintf(url, sizeof(url), "https://api.weather.gov/alerts/active?point=%.4f,%.4f", placeLat, placeLon);
  nAlerts = 0;
  alertLive = false;
  if (!httpGet(url, packBuf, 20000, true)) return;
  alertLive = true;
  const char *p = packBuf;
  while (nAlerts < 4) {
    const char *ev = strstr(p, "\"event\":\"");
    if (!ev) break;
    AlertItem &a = alerts[nAlerts];
    copyQuoted(ev + 9, a.event, sizeof(a.event));
    a.ends[0] = a.head[0] = 0;
    const char *en = strstr(ev, "\"ends\":");
    if (en && en < ev + 800) {
      const char *q = strchr(en + 7, '"');
      if (q) copyQuoted(q, a.ends, sizeof(a.ends));
    }
    const char *hd = strstr(ev, "\"headline\":\"");
    if (hd && hd < ev + 1200) copyQuoted(hd + 12, a.head, sizeof(a.head));
    nAlerts++;
    p = ev + 9;
  }
}
static void readQuakeExtra(QuakeItem &q, const char *from, const char *until) {
  const char *co = strstr(from, "\"coordinates\":[");
  if (co && (!until || co < until)) {
    const char *n = co + 15;
    while (*n == ' ') n++;
    q.lon = (float)atof(n);
    const char *c1 = strchr(n, ',');
    if (c1) {
      q.lat = (float)atof(c1 + 1);
      const char *c2 = strchr(c1 + 1, ',');
      if (c2) q.depth = (float)atof(c2 + 1);
    }
  }
  const char *st = strstr(from, "\"status\":\"");
  if (st && (!until || st < until)) copyQuoted(st + 10, q.status, sizeof(q.status));
  const char *mt = strstr(from, "\"magType\":\"");
  if (mt && (!until || mt < until)) copyQuoted(mt + 11, q.magType, sizeof(q.magType));
  const char *al = strstr(from, "\"alert\":\"");
  if (al && (!until || al < until)) copyQuoted(al + 9, q.alert, sizeof(q.alert));
  const char *fe = strstr(from, "\"felt\":");
  if (fe && (!until || fe < until) && fe[7] != 'n') q.felt = atoi(fe + 7);
  const char *ns = strstr(from, "\"nst\":");
  if (ns && (!until || ns < until) && ns[6] != 'n') q.nst = atoi(ns + 6);
  const char *ts = strstr(from, "\"tsunami\":");
  if (ts && (!until || ts < until)) q.tsunami = atoi(ts + 11) != 0;
}
static int parseQuakes(QuakeItem *dest, int maxn) {
  int n = 0;
  const char *p = packBuf;
  while (n < maxn) {
    const char *mg = strstr(p, "\"mag\":");
    if (!mg) break;
    const char *pl = strstr(mg, "\"place\":\"");
    const char *tm = strstr(mg, "\"time\":");
    if (!pl || !tm) break;
    QuakeItem &q = dest[n];
    q.mag = (float)atof(mg + 6);
    q.lat = 0;
    q.lon = 0;
    q.depth = -1;
    q.felt = -1;
    q.nst = -1;
    q.status[0] = q.magType[0] = q.alert[0] = 0;
    q.tsunami = false;
    copyQuoted(pl + 9, q.place, sizeof(q.place));
    q.when = (time_t)(atof(tm + 7) / 1000.0);
    const char *nextMag = strstr(pl + 9, "\"mag\":");
    readQuakeExtra(q, mg, nextMag);
    n++;
    p = pl + 9;
  }
  return n;
}
static void pullQuakes() {
  if (!ensurePack()) return;
  nQuakes = 0;
  if (placeSet) {
    char url[240];
    snprintf(url, sizeof(url),
             "https://earthquake.usgs.gov/fdsnws/event/1/query?format=geojson"
             "&latitude=%.4f&longitude=%.4f&maxradiuskm=800&minmagnitude=2.5&orderby=time&limit=6",
             placeLat, placeLon);
    if (httpGet(url, packBuf, 20000, true)) nQuakes = parseQuakes(quakes, 6);
  }
  nWorld = 0;
  if (httpGet("https://earthquake.usgs.gov/fdsnws/event/1/query?format=geojson"
              "&minmagnitude=4.5&orderby=time&limit=16",
              packBuf, 27000, true))
    nWorld = parseQuakes(worldQ, 16);
}
static void considerStation(const char *win, const char *latp) {
  float lat = (float)atof(latp + 6);
  const char *lonp = strstr(latp, "\"lng\":");
  if (!lonp || lonp > latp + 80) lonp = strstr(latp, "\"lon\":");
  if (!lonp || lonp > latp + 120) return;
  float lon = (float)atof(lonp + 6);
  float dlat = (lat - placeLat) * 111.0f;
  float dlon = (lon - placeLon) * 111.0f * cosf(placeLat * 0.0174533f);
  float km = sqrtf(dlat * dlat + dlon * dlon);
  if (km > 160.0f) return;
  const char *id = strstr(latp - 40 > win ? latp - 40 : win, "\"id\":\"");
  if (!id || id > latp) return;
  if (tideId[0] && km >= tideBestKm) return;
  tideBestKm = km;
  copyQuoted(id + 6, tideId, sizeof(tideId));
  const char *nm = strstr(id, "\"name\":\"");
  if (nm && nm < latp + 160) copyQuoted(nm + 8, tideName, sizeof(tideName));
}
static void pullTide() {
  if (!placeSet || !showTide) return;
  if (!tideId[0]) {
    WiFiClientSecure cli;
    cli.setInsecure();
    HTTPClient http;
    noteHttp(http);
    const char *url = "https://api.tidesandcurrents.noaa.gov/mdapi/prod/webapi/stations.json?type=tidepredictions";
    tideBestKm = 99999.0f;
    if (http.begin(cli, url)) {
      int code = http.GET();
      if (code == 200) {
        char win[700];
        int fill = 0;
        uint32_t t0 = millis();
        int got = 0;
        while (got < 2000000 && millis() - t0 < 25000) {
          int room = (int)sizeof(win) - 1 - fill;
          if (room < 80 && fill > 120) {
            memmove(win, win + fill - 120, 120);
            fill = 120;
            room = (int)sizeof(win) - 1 - fill;
          }
          int av = http.getStream().available();
          if (av <= 0) {
            if (!http.connected()) break;
            delay(2);
            continue;
          }
          if (av > 1024) av = 1024;
          if (av > room) av = room;
          int r = http.getStream().readBytes((uint8_t *)win + fill, av);
          if (r <= 0) break;
          fill += r;
          got += r;
          win[fill] = 0;
          delay(3);
          char *p = win;
          while ((p = strstr(p, "\"lat\":"))) {
            considerStation(win, p);
            p += 6;
          }
        }
      }
      http.end();
    }
    if (tideId[0]) savePrefs();
  }
  if (!tideId[0] || !ensurePack()) return;
  time_t now = time(nullptr);
  struct tm t;
  gmtime_r(&now, &t);
  char url[240];
  snprintf(url, sizeof(url),
           "https://api.tidesandcurrents.noaa.gov/api/prod/datagetter?begin_date=%04d%02d%02d"
           "&range=48&station=%s&product=predictions&datum=MLLW&time_zone=lst_ldt&units=english"
           "&interval=hilo&format=json",
           t.tm_year + 1900, t.tm_mon + 1, t.tm_mday, tideId);
  nTides = 0;
  if (!httpGet(url, packBuf, 8000, true)) return;
  const char *p = packBuf;
  while (nTides < 4) {
    const char *tp = strstr(p, "\"t\":\"");
    const char *vv = tp ? strstr(tp, "\"v\":\"") : nullptr;
    const char *ty = vv ? strstr(vv, "\"type\":\"") : nullptr;
    if (!tp || !vv || !ty) break;
    char when[20], kind[4];
    copyQuoted(tp + 5, when, sizeof(when));
    copyQuoted(ty + 8, kind, sizeof(kind));
    float ft = (float)atof(vv + 5);
    const char *word = kind[0] == 'H' ? "High" : "Low";
    snprintf(tides[nTides].line, sizeof(tides[nTides].line), "%s  %s  %.1f ft", word, when + 11, ft);
    nTides++;
    p = ty + 8;
  }
}
static bool radarColor(uint16_t p) {
  int r = (p >> 11) & 31;
  int g = (p >> 5) & 63;
  int b = p & 31;
  if (r > 24 && g > 48 && b > 22) return false;
  int mx = r;
  int mn = r;
  if (g > mx) mx = g;
  if (b > mx) mx = b;
  if (g < mn) mn = g;
  if (b < mn) mn = b;
  if (mx - mn < 10) return false;
  bool green = g > 30 && g > r + 8 && g > b + 6;
  bool yellow = r > 16 && g > 30 && b < 14 && g + 4 > r;
  bool red = r > 20 && r > g + 4 && b < 16;
  return green || yellow || red;
}
static bool jpgPlot(int16_t x, int16_t y, uint16_t w, uint16_t h, uint16_t *bitmap) {
  if (!mapFb) return 0;
  for (uint16_t j = 0; j < h; j++) {
    int yy = y + j;
    if (yy < 0 || yy >= MAP_H) continue;
    for (uint16_t i = 0; i < w; i++) {
      int xx = x + i;
      if (xx < 0 || xx >= MAP_W) continue;
      uint16_t p = bitmap[j * w + i];
      if (mapStamp == 1 && !radarColor(p)) continue;
      mapFb[yy * MAP_W + xx] = shade565(p);
    }
    if ((j & 7) == 7) delay(1);
  }
  return 1;
}
static bool pullJpg(const char *url, bool secure, int stamp) {
  mapStamp = stamp;
  HTTPClient http;
  http.setTimeout(12000);
  http.setConnectTimeout(4000);
  http.addHeader("User-Agent", "radar-wx/1.0");
  http.addHeader("Accept", "image/jpeg");
  bool began = false;
  WiFiClient plain;
  WiFiClientSecure tls;
  if (secure) {
    tls.setInsecure();
    began = http.begin(tls, url);
  } else began = http.begin(plain, url);
  if (!began) {
    mapStamp = 0;
    return false;
  }
  bool ok = false;
  if (http.GET() == 200) {
    int cap = 180000;
    uint8_t *jpg = (uint8_t *)psGap(cap);
    if (!jpg) jpg = (uint8_t *)malloc(cap + 1024);
    if (jpg) {
      int got = 0;
      uint32_t t0 = millis();
      while (got < cap && millis() - t0 < 12000) {
        int n = http.getStream().available();
        if (n > 0) {
          if (n > 1024) n = 1024;
          if (got + n > cap) n = cap - got;
          uint8_t lane[1024];
          int r = http.getStream().readBytes(lane, n);
          if (r <= 0) break;
          memcpy(jpg + got, lane, (size_t)r);
          got += r;
          delay(3);
          continue;
        }
        if (!http.connected()) break;
        delay(2);
      }
      if (got > 400) {
        TJpgDec.setJpgScale(1);
        TJpgDec.setCallback(jpgPlot);
        TJpgDec.setSwapBytes(false);
        jpgBusy = true;
        int rc = TJpgDec.drawJpg(0, 0, jpg, (uint32_t)got);
        if (rc != 0) {
          TJpgDec.setSwapBytes(true);
          rc = TJpgDec.drawJpg(0, 0, jpg, (uint32_t)got);
        }
        jpgBusy = false;
        ok = rc == 0;
      }
      free(jpg);
    }
  }
  http.end();
  mapStamp = 0;
  return ok;
}
static void pullMap() {
  if (!placeSet || !stormOn) return;
  if (!mapFb) {
    mapFb = (uint16_t *)ps_malloc((size_t)MAP_W * MAP_H * 2);
    if (!mapFb) mapFb = (uint16_t *)malloc((size_t)MAP_W * MAP_H * 2);
  }
  if (!mapFb) return;
  float c = cosf(placeLat * 0.0174533f);
  if (c < 0.3f) c = 0.3f;
  float dLon = 2.46f / c;
  float dLat = dLon * ((float)MAP_H / (float)MAP_W);
  mapWest = placeLon - dLon;
  mapEast = placeLon + dLon;
  mapSouth = placeLat - dLat;
  mapNorth = placeLat + dLat;
  uint16_t sea = rgb(8, 24, 48);
  for (int y = 0; y < MAP_H; y++) {
    uint16_t *row = mapFb + y * MAP_W;
    for (int x = 0; x < MAP_W; x++) row[x] = sea;
    if ((y & 7) == 7) delay(1);
  }
  char url[420];
  snprintf(url, sizeof(url),
           "https://server.arcgisonline.com/ArcGIS/rest/services/World_Imagery/MapServer/export?"
           "bbox=%.4f,%.4f,%.4f,%.4f&bboxSR=4326&imageSR=4326&size=%d,%d&format=jpg&f=image",
           mapWest, mapSouth, mapEast, mapNorth, MAP_W, MAP_H);
  bool base = pullJpg(url, true, 0);
  snprintf(url, sizeof(url),
           "http://mesonet.agron.iastate.edu/cgi-bin/wms/nexrad/n0q.cgi?SERVICE=WMS&REQUEST=GetMap"
           "&VERSION=1.1.1&LAYERS=nexrad-n0q&FORMAT=image/jpeg&SRS=EPSG:4326"
           "&BBOX=%.4f,%.4f,%.4f,%.4f&WIDTH=%d&HEIGHT=%d",
           mapWest, mapSouth, mapEast, mapNorth, MAP_W, MAP_H);
  bool storm = pullJpg(url, false, 1);
  mapOk = base || storm;
}
static void urlEncode(const char *in, char *out, int n) {
  int j = 0;
  for (int i = 0; in[i] && j < n - 4; i++) {
    char c = in[i];
    if (isalnum((unsigned char)c)) out[j++] = c;
    else if (c == ' ') { out[j++] = '%'; out[j++] = '2'; out[j++] = '0'; }
    else { out[j++] = '%'; out[j++] = '2'; out[j++] = 'C'; }
  }
  out[j] = 0;
}
static void pullFind() {
  if (!ensurePack()) return;
  char enc[80], url[220];
  urlEncode(editBuf, enc, sizeof(enc));
  snprintf(url, sizeof(url),
           "https://nominatim.openstreetmap.org/search?q=%s&format=json&limit=4&countrycodes=us",
           enc);
  nHits = 0;
  if (!httpGet(url, packBuf, 6000, true)) {
    strlcpy(placeMsg, "search failed", sizeof(placeMsg));
    return;
  }
  const char *p = packBuf;
  while (nHits < 4) {
    const char *latk = strstr(p, "\"lat\":\"");
    if (!latk) break;
    float la = (float)atof(latk + 7);
    const char *lonk = strstr(latk, "\"lon\":\"");
    if (!lonk) break;
    float lo = (float)atof(lonk + 7);
    const char *nk = strstr(lonk, "\"display_name\":\"");
    if (!nk) break;
    char raw[90];
    copyQuoted(nk + 16, raw, sizeof(raw));
    placeCity(raw, hits[nHits].label, sizeof(hits[nHits].label));
    hits[nHits].lat = la;
    hits[nHits].lon = lo;
    nHits++;
    p = nk + 16;
  }
  strlcpy(placeMsg, nHits ? "" : "no match", sizeof(placeMsg));
}

static void chip(int x, int y, int w, int h, const char *t, bool on) {
  gfx->fillRoundRect(x, y, w, h, 10, on ? COL_HOT : COL_DIM);
  gfx->drawRoundRect(x, y, w, h, 10, on ? rgb(255, 230, 160) : COL_RIM);
  if (on) gfx->fillRect(x + 14, y + h - 7, w - 28, 3, rgb(120, 70, 10));
  gfx->setTextColor(on ? COL_BG : COL_TXT, on ? COL_HOT : COL_DIM);
  gfx->setTextSize(2);
  centre(t, x + w / 2, y + (h / 2) - 8);
}
static void drawFoot() {
  const char *lab[] = {"NOW", "24H", "WEEK", "RADAR", "MORE"};
  int ids[] = {PG_NOW, PG_HOURS, PG_WEEK, PG_RADAR, PG_MORE};
  int bw = 152;
  gfx->fillRect(0, 414, PW, 66, COL_DOCK);
  gfx->fillRect(0, 414, PW, 2, COL_RIM);
  for (int i = 0; i < 5; i++) chip(8 + i * (bw + 6), 420, bw, 52, lab[i], page == ids[i]);
}
static int footAt(int x, int y) {
  if (y < 420) return -1;
  int bw = 152;
  for (int i = 0; i < 5; i++) {
    int x0 = 8 + i * (bw + 6);
    if (x >= x0 && x <= x0 + bw) return i;
  }
  return -1;
}
static void homeChip() { chip(640, 8, 148, 44, "BACK", false); }
static bool homeHit(int x, int y) { return hit(x, y, 640, 8, 788, 52); }

static int freshQuake() {
  time_t now;
  if (!liveClock(&now)) return -1;
  int best = -1;
  for (int i = 0; i < nQuakes; i++) {
    if (quakes[i].when <= 0) continue;
    time_t age = now - quakes[i].when;
    if (age < 0 || age > 3600) continue;
    if (quakes[i].when == quakeMuteWhen) continue;
    if (best < 0 || quakes[i].when > quakes[best].when) best = i;
  }
  return best;
}
static void drawAlertBar() {
  int q = freshQuake();
  bool nws = placeSet && nAlerts && (!alertMute[0] || strcmp(alertMute, alerts[0].event));
  bool hot = q >= 0 || nws;
  gfx->fillRoundRect(12, 6, 776, 46, 10, hot ? rgb(64, 24, 16) : COL_DIM);
  gfx->fillRect(12, 10, 8, 38, hot ? COL_AMB : (alertLive ? COL_UP : COL_RIM));
  gfx->setTextSize(3);
  if (!placeSet) {
    gfx->setTextColor(COL_MID, COL_DIM);
    centre("set a city or ZIP", 400, 16);
    return;
  }
  if (q >= 0) {
    char line[48];
    snprintf(line, sizeof(line), "M%.1f quake", quakes[q].mag);
    gfx->setTextColor(COL_AMB, rgb(64, 24, 16));
    centre(line, 400, 16);
    return;
  }
  if (nws) {
    gfx->setTextColor(COL_AMB, rgb(64, 24, 16));
    centre(alerts[0].event, 400, 16);
    return;
  }
  gfx->setTextColor(alertLive ? COL_UP : COL_MID, COL_DIM);
  char quiet[24];
  if (nDays) strlcpy(quiet, wxWord(dayCode[0]), sizeof(quiet));
  else if (wxOk) strlcpy(quiet, wxWord(wxCode), sizeof(quiet));
  else strlcpy(quiet, "no alerts", sizeof(quiet));
  centre(quiet, 400, 16);
}
static void drawClockBlock() {
  gfx->fillRoundRect(12, 58, 468, 110, 12, COL_CARD);
  gfx->drawRoundRect(12, 58, 468, 110, 12, COL_RIM);
  time_t now;
  gfx->setTextColor(COL_TXT, COL_CARD);
  if (!liveClock(&now)) {
    gfx->setTextSize(3);
    gfx->setCursor(28, 96);
    gfx->print("time waiting");
    return;
  }
  struct tm t;
  localtime_r(&now, &t);
  char line[28];
  fmtClock(line, sizeof(line), t.tm_hour * 60 + t.tm_min);
  gfx->setTextSize(5);
  gfx->setCursor(28, 66);
  gfx->print(line);
  snprintf(line, sizeof(line), "%s  %s %d", WDAY[t.tm_wday], MON[t.tm_mon], t.tm_mday);
  gfx->setTextSize(2);
  gfx->setTextColor(COL_HOT, COL_CARD);
  gfx->setCursor(28, 118);
  gfx->print(line);
  if (placeName[0]) {
    gfx->setTextColor(COL_MID, COL_CARD);
    gfx->setCursor(28, 142);
    gfx->print(placeName);
  }
  shownMin = t.tm_hour * 60 + t.tm_min;
}
static void drawSunArc(int x, int y, int w, int h) {
  uint16_t skyBase = rgb(12, 24, 48);
  gfx->fillRoundRect(x, y, w, h, 14, skyBase);
  int skyTop = y + 8;
  int skyBot = y + h - 46;
  if (skyBot < skyTop + 20) skyBot = y + h - 16;
  for (int i = 0; i < 10; i++) {
    int y0 = skyTop + (skyBot - skyTop) * i / 10;
    int y1 = skyTop + (skyBot - skyTop) * (i + 1) / 10;
    int r = 18 + i * 18;
    int g = 36 + i * 11;
    int b = 78 - i * 4;
    if (r > 220) r = 220;
    if (g > 150) g = 150;
    if (b < 36) b = 36;
    gfx->fillRect(x + 10, y0, w - 20, y1 - y0 + 1, rgb(r, g, b));
  }
  gfx->fillRect(x + 10, skyBot, w - 20, 10, rgb(18, 52, 36));
  gfx->drawFastHLine(x + 10, skyBot, w - 20, rgb(255, 214, 120));
  gfx->drawRoundRect(x, y, w, h, 14, COL_RIM);
  int cx = x + w / 2;
  int base = y + h - 28;
  int rad = w / 2 - 36;
  if (rad > h - 70) rad = h - 70;
  if (rad < 40) rad = 40;
  uint16_t arc = rgb(80, 170, 220);
  for (int deg = 0; deg <= 180; deg += 4) {
    float a = (180 - deg) * (float)M_PI / 180.0f;
    int px = cx + (int)(cosf(a) * rad);
    int py = base - (int)(sinf(a) * rad);
    gfx->fillCircle(px, py, (deg % 30 == 0) ? 4 : 2, arc);
  }
  int rise = sunRiseMin, setm = sunSetMin;
  time_t now;
  int nowMin = 12 * 60;
  if (liveClock(&now)) {
    struct tm t;
    localtime_r(&now, &t);
    nowMin = t.tm_hour * 60 + t.tm_min;
  }
  float frac = 0.5f;
  if (rise >= 0 && setm > rise) {
    if (nowMin <= rise) frac = 0;
    else if (nowMin >= setm) frac = 1;
    else frac = (float)(nowMin - rise) / (float)(setm - rise);
  }
  float sa = (180.0f - frac * 180.0f) * (float)M_PI / 180.0f;
  int sx = cx + (int)(cosf(sa) * rad);
  int sy = base - (int)(sinf(sa) * rad);
  bool up = rise >= 0 && setm > rise && nowMin >= rise && nowMin < setm;
  if (up) blitIcon(sx - 24, sy - 24, ICON_SUN);
  else gfx->fillCircle(sx, sy, 11, COL_HOT);
  gfx->setTextSize(2);
  gfx->setTextColor(COL_HOT, skyBase);
  gfx->setCursor(x + 12, base + 4);
  char sunTxt[12];
  fmtClock(sunTxt, sizeof(sunTxt), sunRiseMin);
  gfx->print(sunTxt);
  gfx->setCursor(x + w - 110, base + 4);
  fmtClock(sunTxt, sizeof(sunTxt), sunSetMin);
  gfx->print(sunTxt);
}
static void statCard(int x, int y, int w, int h) {
  gfx->fillRoundRect(x, y, w, h, 10, COL_CARD);
  gfx->drawRoundRect(x, y, w, h, 10, COL_RIM);
}
static void drawWindLine() {
  statCard(12, 292, 228, 54);
  gfx->setTextSize(1);
  gfx->setTextColor(COL_MID, COL_CARD);
  gfx->setCursor(24, 298);
  gfx->print("WIND");
  char line[32];
  if (wxOk || windSeen) snprintf(line, sizeof(line), "%s  %d mph", dirWord(wxDir), wxWind);
  else strlcpy(line, "--", sizeof(line));
  gfx->setTextSize(2);
  gfx->setTextColor(COL_TXT, COL_CARD);
  gfx->setCursor(24, 316);
  gfx->print(line);
}
static void drawNowFacts() {
  drawAlertBar();
  drawClockBlock();
  statCard(12, 176, 468, 106);
  blitIcon(28, 196, wxOk ? iconFor(wxCode) : ICON_CLOUD);
  gfx->setTextColor(COL_TXT, COL_CARD);
  gfx->setTextSize(6);
  gfx->setCursor(90, 184);
  if (wxOk) gfx->print(showDeg(wxTemp));
  else gfx->print("--");
  gfx->setTextSize(3);
  gfx->print(degUnit());
  gfx->setTextSize(3);
  gfx->setCursor(90, 242);
  gfx->setTextColor(COL_HOT, COL_CARD);
  gfx->print(wxOk ? wxWord(wxCode) : "--");
  drawWindLine();
  statCard(252, 292, 228, 54);
  gfx->setTextSize(1);
  gfx->setTextColor(COL_MID, COL_CARD);
  gfx->setCursor(264, 298);
  gfx->print("HUMIDITY");
  char line[40];
  gfx->setTextSize(2);
  gfx->setTextColor(COL_TXT, COL_CARD);
  gfx->setCursor(264, 316);
  if (wxOk) snprintf(line, sizeof(line), "%d%%   feels %d", wxRh, showDeg(wxFeel));
  else strlcpy(line, "--", sizeof(line));
  gfx->print(line);
  statCard(12, 354, 228, 54);
  gfx->setTextSize(1);
  gfx->setTextColor(COL_MID, COL_CARD);
  gfx->setCursor(24, 360);
  gfx->print("TODAY");
  gfx->setTextSize(2);
  gfx->setTextColor(COL_TXT, COL_CARD);
  gfx->setCursor(24, 378);
  if (nDays) snprintf(line, sizeof(line), "High %d  Low %d", showDeg(dayHi[0]), showDeg(dayLo[0]));
  else strlcpy(line, "High --  Low --", sizeof(line));
  gfx->print(line);
  statCard(252, 354, 228, 54);
  gfx->setTextSize(1);
  gfx->setTextColor(COL_MID, COL_CARD);
  gfx->setCursor(264, 360);
  gfx->print("MOON");
  time_t now;
  if (liveClock(&now)) snprintf(line, sizeof(line), "moon phase %d%%", moonPct(now));
  else strlcpy(line, "moon phase --", sizeof(line));
  gfx->setTextSize(2);
  gfx->setTextColor(COL_TXT, COL_CARD);
  gfx->setCursor(264, 378);
  gfx->print(line);
}
static void paintOnCard(int x, int y, int size, uint16_t fg, const char *s) {
  gfx->setTextColor(fg, COL_CARD);
  gfx->setTextSize(size);
  gfx->setCursor(x, y);
  gfx->print(s);
  gfx->print("   ");
}
static void drawLiveNumbers() {
  char line[48];
  gfx->setTextColor(COL_TXT, COL_CARD);
  gfx->setTextSize(6);
  gfx->setCursor(90, 184);
  if (wxOk) gfx->print(showDeg(wxTemp));
  else gfx->print("--");
  gfx->print(" ");
  gfx->setTextSize(3);
  gfx->print(degUnit());
  gfx->setTextColor(COL_HOT, COL_CARD);
  gfx->setCursor(90, 242);
  gfx->print(wxOk ? wxWord(wxCode) : "--");
  gfx->print("          ");
  if (wxOk || windSeen) snprintf(line, sizeof(line), "%s  %d mph", dirWord(wxDir), wxWind);
  else strlcpy(line, "--", sizeof(line));
  paintOnCard(24, 316, 2, COL_TXT, line);
  if (wxOk) snprintf(line, sizeof(line), "%d%%   feels %d", wxRh, showDeg(wxFeel));
  else strlcpy(line, "--", sizeof(line));
  paintOnCard(264, 316, 2, COL_TXT, line);
  if (nDays) snprintf(line, sizeof(line), "High %d  Low %d", showDeg(dayHi[0]), showDeg(dayLo[0]));
  else strlcpy(line, "High --  Low --", sizeof(line));
  paintOnCard(24, 378, 2, COL_TXT, line);
  time_t now;
  if (liveClock(&now)) snprintf(line, sizeof(line), "moon phase %d%%", moonPct(now));
  else strlcpy(line, "moon phase --", sizeof(line));
  paintOnCard(264, 378, 2, COL_TXT, line);
  if (placeName[0]) {
    gfx->setTextColor(COL_MID, COL_CARD);
    gfx->setTextSize(2);
    gfx->setCursor(28, 142);
    gfx->print(placeName);
    gfx->print("          ");
  }
  if (sunRiseMin >= 0 && sunSetMin > sunRiseMin) drawSunArc(492, 58, 296, 350);
}
static void drawNow() {
  for (int i = 0; i < 8; i++)
    gfx->fillRect(0, i * 14, PW, 14, rgb(8 + i, 16 + i * 2, 32 + i * 4));
  drawNowFacts();
  drawSunArc(492, 58, 296, 350);
  drawFoot();
}
static void drawHours() {
  homeChip();
  gfx->setTextSize(3);
  gfx->setTextColor(COL_HOT, COL_BG);
  gfx->setCursor(16, 14);
  gfx->print("24 HOURS");
  statCard(16, 58, 768, 300);
  int base = 300;
  gfx->drawFastHLine(32, base, 736, COL_RIM);
  int tLo = 999, tHi = -999;
  for (int i = 0; i < nHours && i < 24; i++) {
    if (hourT[i] < tLo) tLo = hourT[i];
    if (hourT[i] > tHi) tHi = hourT[i];
  }
  if (tHi <= tLo) tHi = tLo + 1;
  int prevX = 0, prevY = 0;
  time_t now;
  int startH = 0;
  if (liveClock(&now)) {
    struct tm tmh;
    localtime_r(&now, &tmh);
    startH = tmh.tm_hour;
  }
  for (int i = 0; i < nHours && i < 24; i++) {
    int x = 36 + i * 30;
    int pop = hourP[i];
    if (pop < 0) pop = 0;
    if (pop > 100) pop = 100;
    int bh = pop * 88 / 100;
    uint16_t c = hourC[i] >= 95 ? rgb(255, 196, 48) : (hourC[i] >= 80 ? rgb(70, 150, 230) : rgb(48, 190, 150));
    if (bh > 8) gfx->fillRoundRect(x, base - bh, 18, bh, 4, c);
    else if (bh > 0) gfx->fillRect(x, base - bh, 18, bh, c);
    int ty = 78 + (tHi - hourT[i]) * 52 / (tHi - tLo);
    if (i) gfx->drawLine(prevX, prevY, x + 9, ty, COL_HOT);
    gfx->fillCircle(x + 9, ty, 3, COL_HOT);
    prevX = x + 9;
    prevY = ty;
    gfx->setTextSize(1);
    gfx->setTextColor(COL_TXT, COL_CARD);
    gfx->setCursor(x, base + 8);
    gfx->print(showDeg(hourT[i]));
    if (i % 4 == 0) {
      int hr = (startH + i) % 24;
      gfx->setTextColor(COL_MID, COL_CARD);
      gfx->setCursor(x, base + 24);
      if (hour24) gfx->print(hr);
      else {
        int h12 = hr % 12;
        if (!h12) h12 = 12;
        gfx->print(h12);
        gfx->print(hr >= 12 ? "p" : "a");
      }
    }
  }
  gfx->setTextSize(2);
  gfx->setTextColor(COL_MID, COL_BG);
  gfx->setCursor(16, 370);
  gfx->print("Bars  rain chance    line  temperature");
  if (wxOk) {
    gfx->setTextColor(COL_HOT, COL_BG);
    gfx->setCursor(560, 370);
    gfx->print(wxWord(wxCode));
  }
  drawFoot();
}
static void drawWeek() {
  homeChip();
  gfx->setTextSize(3);
  gfx->setTextColor(COL_HOT, COL_BG);
  gfx->setCursor(16, 12);
  gfx->print("WEEK");
  time_t now = time(nullptr);
  struct tm t;
  localtime_r(&now, &t);
  for (int i = 0; i < nDays && i < 7; i++) {
    int x = 12 + i * 112;
    gfx->fillRoundRect(x, 58, 104, 228, 10, COL_CARD);
    gfx->drawRoundRect(x, 58, 104, 228, 10, COL_RIM);
    gfx->fillRect(x + 8, 66, 88, 6, i == 0 ? COL_HOT : COL_RIM);
    gfx->setTextSize(2);
    gfx->setTextColor(COL_HOT, COL_CARD);
    int wd = (t.tm_wday + i) % 7;
    centre(i ? WDAY[wd] : "Today", x + 52, 78);
    blitIcon(x + 28, 104, iconFor(dayCode[i]));
    char line[16];
    gfx->setTextColor(COL_TXT, COL_CARD);
    snprintf(line, sizeof(line), "%d", showDeg(dayHi[i]));
    centre(line, x + 52, 160);
    gfx->setTextColor(COL_MID, COL_CARD);
    snprintf(line, sizeof(line), "%d", showDeg(dayLo[i]));
    centre(line, x + 52, 184);
    gfx->setTextSize(1);
    centre(wxWord(dayCode[i]), x + 52, 214);
    int pop = dayPop[i];
    if (pop < 0) pop = 0;
    if (pop > 100) pop = 100;
    gfx->fillRoundRect(x + 12, 246, 80, 10, 3, rgb(20, 40, 64));
    if (pop) gfx->fillRoundRect(x + 12, 246, pop * 80 / 100, 10, 3, rgb(70, 170, 230));
    snprintf(line, sizeof(line), "%d%%", pop);
    gfx->setTextColor(COL_TXT, COL_CARD);
    centre(line, x + 52, 262);
  }
  gfx->fillRoundRect(16, 296, 768, 108, 10, COL_CARD);
  gfx->drawRoundRect(16, 296, 768, 108, 10, COL_RIM);
  gfx->fillRect(24, 308, 6, 84, COL_HOT);
  gfx->setTextSize(2);
  gfx->setTextColor(COL_TXT, COL_CARD);
  const char *note = weekLine[0] ? weekLine : "the weekly line is waiting";
  char row[64];
  int cut = 0;
  while (note[cut] && cut < 52) cut++;
  if (note[cut]) {
    while (cut > 20 && note[cut] != ' ') cut--;
    if (note[cut] != ' ') cut = 52;
  }
  memcpy(row, note, cut);
  row[cut] = 0;
  gfx->setCursor(42, 318);
  gfx->print(row);
  if (note[cut]) {
    gfx->setCursor(42, 350);
    gfx->print(note[cut] == ' ' ? note + cut + 1 : note + cut);
  }
  drawFoot();
}
static void drawCities(int x0, int y0) {
  float dw = mapEast - mapWest, dh = mapNorth - mapSouth;
  if (dw < 0.01f || dh < 0.01f) return;
  gfx->setTextSize(2);
  int used = 0;
  for (unsigned i = 0; i < sizeof(CITIES) / sizeof(CITIES[0]); i++) {
    float lon = CITIES[i].lon, lat = CITIES[i].lat;
    if (lon < mapWest || lon > mapEast || lat < mapSouth || lat > mapNorth) continue;
    int x = x0 + (int)((lon - mapWest) / dw * MAP_W);
    int y = y0 + (int)((mapNorth - lat) / dh * MAP_H);
    if (used > 8) break;
    gfx->fillCircle(x, y, 4, COL_HOT);
    gfx->setTextColor(COL_TXT, COL_BG);
    gfx->setCursor(x + 6, y - 8);
    gfx->print(CITIES[i].name);
    used++;
  }
}
static void drawRadar() {
  homeChip();
  gfx->setTextSize(3);
  gfx->setTextColor(COL_HOT, COL_BG);
  gfx->setCursor(16, 12);
  gfx->print("RADAR");
  if (!stormOn) {
    gfx->setTextSize(2);
    gfx->setTextColor(COL_TXT, COL_BG);
    gfx->setCursor(16, 180);
    gfx->print("Storms are off. Turn them on in SET.");
    drawFoot();
    return;
  }
  for (int i = 0; i < 10; i++) {
    int k = 9 - i;
    int r = 30 + k * 22;
    int g = k < 5 ? 80 + k * 28 : 220 - (k - 5) * 30;
    int b = k < 3 ? 50 : 30;
    if (r > 255) r = 255;
    if (g < 40) g = 40;
    gfx->fillRect(18, 78 + i * 26, 18, 26, rgb(r, g, b));
  }
  gfx->setTextSize(1);
  gfx->setTextColor(COL_MID, COL_BG);
  gfx->setCursor(40, 78);
  gfx->print("60");
  gfx->setCursor(40, 320);
  gfx->print("0");
  gfx->drawRoundRect(76, 66, MAP_W + 8, MAP_H + 8, 8, COL_RIM);
  if (mapOk && mapFb) {
    gfx->draw16bitRGBBitmap(80, 70, mapFb, MAP_W, MAP_H);
    drawCities(80, 70);
    if (placeSet) {
      int cx = 80 + MAP_W / 2;
      int cy = 70 + MAP_H / 2;
      gfx->fillCircle(cx, cy, 5, rgb(255, 70, 180));
      const char *nm = placeName[0] ? placeName : "here";
      int tw = (int)strlen(nm) * 12 + 8;
      gfx->fillRoundRect(cx + 8, cy - 12, tw, 24, 4, COL_BG);
      gfx->setTextSize(2);
      gfx->setTextColor(COL_TXT, COL_BG);
      gfx->setCursor(cx + 12, cy - 8);
      gfx->print(nm);
    }
  } else {
    gfx->fillRoundRect(80, 70, MAP_W, MAP_H, 8, COL_CARD);
    gfx->setTextSize(2);
    gfx->setTextColor(COL_MID, COL_CARD);
    centre("storm clouds waiting", 400, 190);
  }
  drawFoot();
}
static void drawAlerts() {
  homeChip();
  chip(16, 8, 160, 44, "CLEAR", false);
  gfx->setTextSize(3);
  gfx->setTextColor(COL_HOT, COL_BG);
  gfx->setCursor(190, 16);
  gfx->print("ALERTS");
  int q = freshQuake();
  int y = 70;
  if (q >= 0) {
    gfx->fillRoundRect(16, y, 768, 72, 10, COL_CARD);
    gfx->drawRoundRect(16, y, 768, 72, 10, COL_RIM);
    gfx->fillRect(20, y + 8, 8, 56, COL_AMB);
    gfx->setTextSize(3);
    gfx->setTextColor(COL_AMB, COL_CARD);
    gfx->setCursor(40, y + 8);
    char line[24];
    snprintf(line, sizeof(line), "M%.1f quake", quakes[q].mag);
    gfx->print(line);
    gfx->setTextSize(2);
    gfx->setTextColor(COL_TXT, COL_CARD);
    gfx->setCursor(40, y + 40);
    gfx->print(quakes[q].place);
    y = 150;
  }
  if (q < 0 && !nAlerts) {
    gfx->setTextSize(3);
    gfx->setTextColor(COL_UP, COL_BG);
    centre("no alerts", 400, 200);
  }
  for (int i = 0; i < nAlerts && y < 340; i++) {
    gfx->fillRoundRect(16, y, 768, 72, 10, COL_CARD);
    gfx->drawRoundRect(16, y, 768, 72, 10, COL_RIM);
    gfx->fillRect(20, y + 8, 8, 56, COL_AMB);
    gfx->setTextSize(3);
    gfx->setTextColor(COL_AMB, COL_CARD);
    gfx->setCursor(40, y + 8);
    gfx->print(alerts[i].event);
    gfx->setTextSize(2);
    gfx->setTextColor(COL_TXT, COL_CARD);
    gfx->setCursor(40, y + 40);
    gfx->print(alerts[i].head[0] ? alerts[i].head : alerts[i].ends);
    y += 80;
  }
  drawFoot();
}
static bool usaPoint(float lat, float lon, int *sx, int *sy) {
  float ix, iy;
  if (lat >= 51.0f && lat <= 71.5f && lon >= -170.0f && lon <= -129.0f) {
    ix = 16.0f + (lon + 170.0f) / 41.0f * 152.0f;
    iy = 16.0f + (71.5f - lat) / 20.5f * 112.0f;
  } else if (lat >= 18.7f && lat <= 22.4f && lon >= -160.3f && lon <= -154.7f) {
    ix = 16.0f + (lon + 160.3f) / 5.6f * 152.0f;
    iy = 156.0f + (22.4f - lat) / 3.7f * 108.0f;
  } else if (lat >= 24.2f && lat <= 49.6f && lon >= -125.0f && lon <= -66.5f) {
    ix = 188.0f + (lon + 125.0f) / 58.5f * 604.0f;
    iy = 8.0f + (49.6f - lat) / 25.4f * 264.0f;
  } else return false;
  int x = (int)ix;
  int y = 56 + (int)iy;
  if (x < 4 || x >= PW - 4 || y < 56 || y >= 348) return false;
  *sx = x;
  *sy = y;
  return true;
}
static int worldX(float lon) { return (int)((lon + 180.0f) * (PW / 360.0f)); }
static int worldY(float lat, int y0, int h) { return y0 + (int)((72.0f - lat) * ((float)h / 134.0f)); }
static int stillW = 800;
static int stillH = 200;
static uint16_t *stillDest = nullptr;
static bool stillPlot(int16_t x, int16_t y, uint16_t w, uint16_t h, uint16_t *bitmap) {
  if (!stillDest || !bitmap) return 0;
  for (uint16_t j = 0; j < h; j++) {
    int yy = y + j;
    if (yy < 0 || yy >= stillH) continue;
    for (uint16_t i = 0; i < w; i++) {
      int xx = x + i;
      if (xx < 0 || xx >= stillW) continue;
      stillDest[yy * stillW + xx] = shade565(bitmap[j * w + i]);
    }
  }
  return 1;
}
static bool buildStill(uint16_t **fb, int h, const uint8_t *jpg, unsigned len) {
  if (*fb) return true;
  if (jpgBusy) return false;
  *fb = (uint16_t *)ps_malloc((size_t)800 * h * 2);
  if (!*fb) *fb = (uint16_t *)malloc((size_t)800 * h * 2);
  if (!*fb) return false;
  uint8_t *ram = (uint8_t *)ps_malloc(len);
  if (!ram) ram = (uint8_t *)malloc(len);
  if (!ram) {
    free(*fb);
    *fb = nullptr;
    return false;
  }
  memcpy_P(ram, jpg, len);
  stillDest = *fb;
  stillW = 800;
  stillH = h;
  memset(stillDest, 0, (size_t)800 * h * 2);
  TJpgDec.setJpgScale(1);
  TJpgDec.setCallback(stillPlot);
  TJpgDec.setSwapBytes(false);
  jpgBusy = true;
  int rc = TJpgDec.drawJpg(0, 0, ram, len);
  if (rc != 0) {
    memset(stillDest, 0, (size_t)800 * h * 2);
    TJpgDec.setSwapBytes(true);
    rc = TJpgDec.drawJpg(0, 0, ram, len);
    TJpgDec.setSwapBytes(false);
  }
  jpgBusy = false;
  free(ram);
  TJpgDec.setCallback(jpgPlot);
  if (rc != 0) {
    free(*fb);
    *fb = nullptr;
    return false;
  }
  return true;
}
static void blitStill(uint16_t *fb, int y0, int h) {
  if (!fb) return;
  for (int y = 0; y < h; y += 8) {
    int rows = 8;
    if (y + rows > h) rows = h - y;
    gfx->draw16bitRGBBitmap(0, y0 + y, fb + (size_t)y * 800, 800, rows);
  }
}
static void dotOne(bool usa, int y0, int h, QuakeItem &q, int id) {
  if (q.lat == 0 && q.lon == 0) return;
  int x, y;
  bool on = usa ? usaPoint(q.lat, q.lon, &x, &y)
                : (x = worldX(q.lon), y = worldY(q.lat, y0, h), y >= y0 && y < y0 + h);
  if (!on) return;
  uint16_t mc = q.mag >= 4 ? COL_AMB : COL_HOT;
  gfx->fillCircle(x, y, q.mag >= 5 ? 10 : 7, mc);
  gfx->drawCircle(x, y, q.mag >= 5 ? 14 : 11, COL_TXT);
  if (nQDots < 32) {
    qDots[nQDots].x = x;
    qDots[nQDots].y = y;
    qDots[nQDots].i = id;
    nQDots++;
  }
}
static void plotQuakeDots(bool usa, int y0, int h) {
  nQDots = 0;
  if (placeSet) {
    int hx, hy;
    bool on = usa ? usaPoint(placeLat, placeLon, &hx, &hy)
                  : (hx = worldX(placeLon), hy = worldY(placeLat, y0, h), hy >= y0 && hy < y0 + h);
    if (on) gfx->fillCircle(hx, hy, 5, rgb(255, 70, 180));
  }
  for (int i = 0; i < nQuakes; i++) dotOne(usa, y0, h, quakes[i], i);
  for (int i = 0; i < nWorld; i++) dotOne(usa, y0, h, worldQ[i], 100 + i);
}
static int dotAt(int x, int y) {
  int best = -1;
  int bestD = 36 * 36;
  for (int i = 0; i < nQDots; i++) {
    int dx = x - qDots[i].x;
    int dy = y - qDots[i].y;
    int d = dx * dx + dy * dy;
    if (d < bestD) {
      bestD = d;
      best = qDots[i].i;
    }
  }
  return best;
}
static void drawQuakeUsa() {
  homeChip();
  chip(16, 8, 120, 44, "LIST", false);
  chip(146, 8, 150, 44, "WORLD", false);
  gfx->setTextSize(3);
  gfx->setTextColor(COL_HOT, COL_BG);
  gfx->setCursor(310, 16);
  gfx->print("USA");
  if (!usaFb && !buildStill(&usaFb, 280, USA_MAP_JPG, USA_MAP_JPG_LEN)) {
    gfx->setTextSize(2);
    gfx->setTextColor(COL_MID, COL_BG);
    if (!jpgBusy) centre("map did not open", 400, 200);
  }
  if (usaFb) blitStill(usaFb, 56, 280);
  plotQuakeDots(true, 56, 280);
  gfx->setTextSize(2);
  gfx->setTextColor(COL_MID, COL_BG);
  gfx->setCursor(16, 360);
  gfx->print("tap a quake");
  drawFoot();
}
static void drawQuakeWorld() {
  homeChip();
  chip(16, 8, 120, 44, "LIST", false);
  chip(146, 8, 120, 44, "USA", false);
  gfx->setTextSize(3);
  gfx->setTextColor(COL_HOT, COL_BG);
  gfx->setCursor(280, 16);
  gfx->print("WORLD");
  if (!worldFb && !buildStill(&worldFb, 200, WORLD_MAP_JPG, WORLD_MAP_JPG_LEN)) {
    gfx->setTextSize(2);
    gfx->setTextColor(COL_MID, COL_BG);
    if (!jpgBusy) centre("map did not open", 400, 200);
  }
  if (worldFb) blitStill(worldFb, 120, 200);
  plotQuakeDots(false, 120, 200);
  gfx->setTextSize(2);
  gfx->setTextColor(COL_MID, COL_BG);
  gfx->setCursor(16, 340);
  gfx->print("4.5 and up, worldwide    tap a quake");
  drawFoot();
}
static int milesBetween(float lat, float lon) {
  if (!placeSet) return -1;
  const float d = 0.0174532925f;
  float p1 = placeLat * d, p2 = lat * d;
  float dp = (lat - placeLat) * d, dl = (lon - placeLon) * d;
  float a = sinf(dp / 2) * sinf(dp / 2) + cosf(p1) * cosf(p2) * sinf(dl / 2) * sinf(dl / 2);
  float km = 6371.0f * 2 * atan2f(sqrtf(a), sqrtf(1 - a));
  return (int)(km * 0.621371f + 0.5f);
}
static const char *compassWord(float lat, float lon) {
  if (!placeSet) return "--";
  float d = 0.0174532925f;
  float y = sinf((lon - placeLon) * d) * cosf(lat * d);
  float x = cosf(placeLat * d) * sinf(lat * d) - sinf(placeLat * d) * cosf(lat * d) * cosf((lon - placeLon) * d);
  int deg = (int)(atan2f(y, x) * 57.2957795f);
  if (deg < 0) deg += 360;
  const char *w[] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"};
  return w[((deg + 22) / 45) & 7];
}
static void factLine(int x, int y, const char *k, const char *v) {
  gfx->setTextSize(2);
  gfx->setTextColor(COL_MID, COL_BG);
  gfx->setCursor(x, y);
  gfx->print(k);
  gfx->setTextColor(COL_TXT, COL_BG);
  gfx->setCursor(x + 150, y);
  gfx->print(v);
}
static void drawQuakeFact() {
  homeChip();
  gfx->setTextSize(3);
  gfx->setTextColor(COL_HOT, COL_BG);
  gfx->setCursor(16, 16);
  gfx->print("QUAKE");
  QuakeItem *qp = nullptr;
  if (qPick >= 100 && qPick - 100 < nWorld) qp = &worldQ[qPick - 100];
  else if (qPick >= 0 && qPick < nQuakes) qp = &quakes[qPick];
  if (!qp) {
    centre("pick a quake", 400, 200);
    drawFoot();
    return;
  }
  QuakeItem &q = *qp;
  char line[72];
  gfx->setTextSize(5);
  gfx->setTextColor(q.mag >= 4 ? COL_AMB : COL_HOT, COL_BG);
  gfx->setCursor(16, 64);
  snprintf(line, sizeof(line), "M%.1f", q.mag);
  gfx->print(line);
  if (q.magType[0]) {
    gfx->setTextSize(2);
    gfx->setTextColor(COL_MID, COL_BG);
    gfx->print("  ");
    gfx->print(q.magType);
  }
  gfx->setTextSize(2);
  gfx->setTextColor(COL_TXT, COL_BG);
  gfx->setCursor(16, 120);
  gfx->print(q.place);
  time_t now = time(nullptr);
  int age = q.when ? (int)((now - q.when) / 60) : -1;
  if (age < 0) strlcpy(line, "time waiting", sizeof(line));
  else snprintf(line, sizeof(line), "%d min ago", age);
  gfx->setCursor(16, 148);
  gfx->print(line);
  snprintf(line, sizeof(line), "%.2f  %.2f", q.lat, q.lon);
  factLine(16, 190, "WHERE", line);
  if (q.depth >= 0) {
    const char *deep = q.depth < 70 ? "shallow" : (q.depth < 300 ? "mid" : "deep");
    snprintf(line, sizeof(line), "%.0f km %s", q.depth, deep);
  } else strlcpy(line, "--", sizeof(line));
  factLine(420, 190, "DEPTH", line);
  int mi = milesBetween(q.lat, q.lon);
  if (mi >= 0) snprintf(line, sizeof(line), "%d mi %s", mi, compassWord(q.lat, q.lon));
  else strlcpy(line, "--", sizeof(line));
  factLine(16, 224, "FROM YOU", line);
  if (mi >= 0) {
    int mins = (int)((mi * 1.60934f) / 3.5f / 60.0f + 0.5f);
    if (mins < 1) strlcpy(line, "under 1 min", sizeof(line));
    else snprintf(line, sizeof(line), "%d min", mins);
  } else strlcpy(line, "--", sizeof(line));
  factLine(420, 224, "WAVE", line);
  if (q.felt >= 0) snprintf(line, sizeof(line), "%d reports", q.felt);
  else strlcpy(line, "--", sizeof(line));
  factLine(16, 258, "FELT", line);
  if (q.nst >= 0) snprintf(line, sizeof(line), "%d stations", q.nst);
  else strlcpy(line, "--", sizeof(line));
  factLine(420, 258, "STATIONS", line);
  factLine(16, 292, "STATUS", q.status[0] ? q.status : "--");
  factLine(420, 292, "ALERT", q.alert[0] ? q.alert : "--");
  gfx->setTextSize(2);
  gfx->setTextColor(q.tsunami ? COL_AMB : COL_MID, COL_BG);
  gfx->setCursor(16, 336);
  gfx->print(q.tsunami ? "TSUNAMI FLAG" : "no tsunami flag");
  drawFoot();
}
static void drawToday() {
  homeChip();
  gfx->setTextSize(3);
  gfx->setTextColor(COL_HOT, COL_BG);
  gfx->setCursor(16, 16);
  gfx->print("TODAY");
  statCard(16, 70, 768, 150);
  int todayCode = nDays ? dayCode[0] : wxCode;
  blitIcon(36, 100, (wxOk || nDays) ? iconFor(todayCode) : ICON_CLOUD);
  gfx->setTextColor(COL_TXT, COL_CARD);
  gfx->setTextSize(6);
  gfx->setCursor(110, 96);
  if (wxOk) gfx->print(showDeg(wxTemp));
  else gfx->print("--");
  gfx->setTextSize(3);
  gfx->print(degUnit());
  gfx->setTextColor(COL_HOT, COL_CARD);
  gfx->setCursor(110, 160);
  gfx->print((wxOk || nDays) ? wxWord(todayCode) : "--");
  char line[72];
  gfx->setTextSize(2);
  gfx->setTextColor(COL_TXT, COL_BG);
  if (nDays) snprintf(line, sizeof(line), "High %d    Low %d    rain %d%%", showDeg(dayHi[0]), showDeg(dayLo[0]), dayPop[0]);
  else strlcpy(line, "High --    Low --", sizeof(line));
  gfx->setCursor(24, 236);
  gfx->print(line);
  gfx->setCursor(24, 264);
  if (wxOk) snprintf(line, sizeof(line), "Feels %d    humidity %d%%    wind %s %d mph", showDeg(wxFeel), wxRh, dirWord(wxDir), wxWind);
  else strlcpy(line, "Feels --    humidity --    wind --", sizeof(line));
  gfx->print(line);
  gfx->setCursor(24, 292);
  char upTxt[12], dnTxt[12];
  fmtClock(upTxt, sizeof(upTxt), sunRiseMin);
  fmtClock(dnTxt, sizeof(dnTxt), sunSetMin);
  snprintf(line, sizeof(line), "Up %s    down %s", upTxt, dnTxt);
  gfx->print(line);
  statCard(16, 324, 768, 84);
  gfx->setTextColor(COL_TXT, COL_CARD);
  const char *note = weekLine[0] ? weekLine : "the daily line is waiting";
  int cut = 0;
  while (note[cut] && cut < 52) cut++;
  if (note[cut]) {
    while (cut > 20 && note[cut] != ' ') cut--;
    if (note[cut] != ' ') cut = 52;
  }
  memcpy(line, note, cut);
  line[cut] = 0;
  gfx->setCursor(28, 340);
  gfx->print(line);
  if (note[cut]) {
    gfx->setCursor(28, 368);
    gfx->print(note[cut] == ' ' ? note + cut + 1 : note + cut);
  }
  drawFoot();
}
static void drawMoonDisk(int cx, int cy, int r, float phase) {
  uint16_t lit = rgb(236, 232, 214);
  uint16_t dark = rgb(28, 32, 42);
  gfx->fillCircle(cx, cy, r, dark);
  if (phase >= 0 && phase <= 1) {
    float k = cosf(phase * 2.0f * (float)M_PI);
    for (int dy = -r; dy <= r; dy++) {
      int span = r * r - dy * dy;
      if (span <= 0) continue;
      int xe = (int)sqrtf((float)span);
      int x1, x2;
      if (phase < 0.5f) {
        x1 = (int)(k * (float)xe);
        x2 = xe;
      } else {
        x1 = -xe;
        x2 = (int)(-k * (float)xe);
      }
      if (x2 > x1) gfx->drawFastHLine(cx + x1, cy + dy, x2 - x1, lit);
    }
  }
  gfx->drawCircle(cx, cy, r, COL_MID);
}
static void drawMoonPage() {
  homeChip();
  gfx->setTextSize(3);
  gfx->setTextColor(COL_HOT, COL_BG);
  gfx->setCursor(16, 16);
  gfx->print("MOON");
  time_t now;
  char line[32];
  if (liveClock(&now)) {
    drawMoonDisk(400, 210, 90, moonFrac(now));
    snprintf(line, sizeof(line), "moon phase %d%%", moonPct(now));
  } else {
    drawMoonDisk(400, 210, 90, 0);
    strlcpy(line, "moon phase --", sizeof(line));
  }
  gfx->setTextSize(3);
  gfx->setTextColor(COL_TXT, COL_BG);
  centre(line, 400, 340);
  drawFoot();
}
static void drawWindPage() {
  homeChip();
  gfx->setTextSize(3);
  gfx->setTextColor(COL_HOT, COL_BG);
  gfx->setCursor(16, 16);
  gfx->print("WIND");
  int cx = 250, cy = 230;
  gfx->drawCircle(cx, cy, 90, COL_RIM);
  gfx->drawCircle(cx, cy, 4, COL_HOT);
  float r = wxDir * 0.0174533f;
  gfx->drawLine(cx, cy, cx + (int)(sinf(r) * 78), cy - (int)(cosf(r) * 78), COL_HOT);
  char line[40];
  gfx->setTextSize(2);
  gfx->setTextColor(COL_HOT, COL_BG);
  if (wxOk) snprintf(line, sizeof(line), "coming from %s", fromWord(wxDir));
  else strlcpy(line, "coming from --", sizeof(line));
  centre(line, cx, 100);
  gfx->setTextSize(4);
  gfx->setTextColor(COL_TXT, COL_BG);
  if (wxOk) snprintf(line, sizeof(line), "%d mph", wxWind);
  else strlcpy(line, "-- mph", sizeof(line));
  centre(line, cx, 340);
  drawFoot();
}
static void drawHumPage() {
  homeChip();
  gfx->setTextSize(3);
  gfx->setTextColor(COL_HOT, COL_BG);
  gfx->setCursor(16, 16);
  gfx->print("HUMIDITY");
  char line[32];
  gfx->setTextSize(6);
  gfx->setTextColor(COL_TXT, COL_BG);
  gfx->setCursor(40, 120);
  if (wxOk) snprintf(line, sizeof(line), "%d%%", wxRh);
  else strlcpy(line, "--", sizeof(line));
  gfx->print(line);
  gfx->setTextSize(3);
  gfx->setTextColor(COL_HOT, COL_BG);
  gfx->setCursor(40, 200);
  if (wxOk) snprintf(line, sizeof(line), "feels %d%s", showDeg(wxFeel), degUnit());
  else strlcpy(line, "feels --", sizeof(line));
  gfx->print(line);
  drawFoot();
}
static void drawQuakes() {
  homeChip();
  chip(200, 8, 140, 44, "USA", false);
  chip(350, 8, 170, 44, "WORLD", false);
  gfx->setTextSize(3);
  gfx->setTextColor(COL_HOT, COL_BG);
  gfx->setCursor(16, 16);
  gfx->print("QUAKES");
  gfx->setTextSize(2);
  gfx->setTextColor(COL_MID, COL_BG);
  gfx->setCursor(16, 56);
  gfx->print("within 500 miles, 2.5 and up");
  if (!nQuakes) {
    centre("none within 500 miles", 400, 220);
    drawFoot();
    return;
  }
  time_t now = time(nullptr);
  for (int i = 0; i < nQuakes; i++) {
    int y = 84 + i * 52;
    gfx->fillRoundRect(16, y, 768, 46, 8, COL_CARD);
    gfx->drawRoundRect(16, y, 768, 46, 8, COL_RIM);
    gfx->fillCircle(46, y + 23, 14, quakes[i].mag >= 4 ? COL_AMB : COL_HOT);
    char line[72];
    int age = (int)((now - quakes[i].when) / 60);
    if (age < 0) age = 0;
    snprintf(line, sizeof(line), "%.1f", quakes[i].mag);
    gfx->setTextSize(1);
    gfx->setTextColor(COL_BG, quakes[i].mag >= 4 ? COL_AMB : COL_HOT);
    centre(line, 46, y + 16);
    snprintf(line, sizeof(line), "%s    %d min", quakes[i].place, age);
    gfx->setTextSize(2);
    gfx->setTextColor(COL_TXT, COL_CARD);
    gfx->setCursor(72, y + 14);
    gfx->print(line);
  }
  drawFoot();
}
static void drawTides() {
  homeChip();
  gfx->setTextSize(3);
  gfx->setTextColor(COL_HOT, COL_BG);
  gfx->setCursor(16, 14);
  gfx->print("TIDES");
  gfx->setTextSize(2);
  gfx->setTextColor(COL_TXT, COL_BG);
  if (!showTide) {
    centre("Tides are off. Turn them on in SET.", 400, 200);
    drawFoot();
    return;
  }
  if (tideName[0]) {
    gfx->setCursor(16, 64);
    gfx->print(tideName);
  }
  if (!nTides) centre(tideId[0] ? "tide times waiting" : "no tide station within 100 miles", 400, 200);
  for (int i = 0; i < nTides; i++) {
    int y = 108 + i * 70;
    bool high = tides[i].line[0] == 'H';
    gfx->fillRoundRect(16, y, 768, 60, 10, COL_CARD);
    gfx->drawRoundRect(16, y, 768, 60, 10, COL_RIM);
    gfx->fillRect(24, y + 10, 8, 40, high ? COL_HOT : rgb(70, 170, 230));
    gfx->setTextSize(3);
    gfx->setTextColor(high ? COL_HOT : COL_TXT, COL_CARD);
    gfx->setCursor(48, y + 16);
    gfx->print(tides[i].line);
  }
  drawFoot();
}
static void drawSunPage() {
  homeChip();
  gfx->setTextSize(3);
  gfx->setTextColor(COL_HOT, COL_BG);
  gfx->setCursor(16, 14);
  gfx->print("SUN");
  drawSunArc(40, 64, 720, 340);
  drawFoot();
}
static void drawKeys(int y0) {
  const char *rows[] = {"1234567890", "qwertyuiop", "asdfghjkl", "zxcvbnm"};
  int lens[] = {10, 10, 9, 7};
  int widths[] = {72, 72, 76, 86};
  for (int r = 0; r < 4; r++) {
    int w = widths[r];
    int total = lens[r] * w + (lens[r] - 1) * 4;
    int x = (PW - total) / 2;
    for (int i = 0; i < lens[r]; i++) {
      char ch = rows[r][i];
      char lab[2] = {(char)(editShift && ch >= 'a' && ch <= 'z' ? ch - 32 : ch), 0};
      chip(x, y0 + r * 40, w, 36, lab, false);
      x += w + 4;
    }
  }
  chip(16, y0 + 164, 170, 40, "CLEAR", false);
  chip(196, y0 + 164, 170, 40, "DELETE", false);
  chip(376, y0 + 164, 170, 40, editShift ? "SHIFT" : "shift", editShift);
  chip(556, y0 + 164, 228, 40, page == PG_WIFI ? "SAVE" : "SEARCH", true);
}
static bool keyPress(int x, int y, int y0, char *typed) {
  const char *rows[] = {"1234567890", "qwertyuiop", "asdfghjkl", "zxcvbnm"};
  int lens[] = {10, 10, 9, 7};
  int widths[] = {72, 72, 76, 86};
  for (int r = 0; r < 4; r++) {
    int w = widths[r];
    int total = lens[r] * w + (lens[r] - 1) * 4;
    int x0 = (PW - total) / 2;
    for (int i = 0; i < lens[r]; i++) {
      if (hit(x, y, x0, y0 + r * 40, x0 + w, y0 + r * 40 + 36)) {
        char ch = rows[r][i];
        if (editShift && ch >= 'a' && ch <= 'z') ch = (char)(ch - 32);
        int n = (int)strlen(editBuf);
        if (n < (int)sizeof(editBuf) - 1) {
          editBuf[n] = ch;
          editBuf[n + 1] = 0;
        }
        *typed = ch;
        return true;
      }
      x0 += w + 4;
    }
  }
  if (hit(x, y, 16, y0 + 164, 186, y0 + 204)) { editBuf[0] = 0; return true; }
  if (hit(x, y, 196, y0 + 164, 366, y0 + 204)) {
    int n = (int)strlen(editBuf);
    if (n) editBuf[n - 1] = 0;
    return true;
  }
  if (hit(x, y, 376, y0 + 164, 546, y0 + 204)) { editShift = !editShift; return true; }
  return false;
}
static void drawPlace() {
  homeChip();
  gfx->setTextSize(3);
  gfx->setTextColor(COL_HOT, COL_BG);
  gfx->setCursor(16, 14);
  gfx->print("PLACE");
  gfx->fillRoundRect(16, 62, 768, 36, 6, COL_CARD);
  gfx->setTextSize(2);
  gfx->setTextColor(COL_TXT, COL_CARD);
  gfx->setCursor(24, 70);
  gfx->print(editBuf[0] ? editBuf : "city or ZIP");
  for (int i = 0; i < nHits; i++) {
    chip(16, 106 + i * 36, 500, 32, hits[i].label, false);
  }
  if (placeMsg[0]) {
    gfx->setTextColor(COL_AMB, COL_BG);
    gfx->setCursor(540, 112);
    gfx->print(placeMsg);
  }
  drawKeys(250);
}
static void drawWifi() {
  homeChip();
  gfx->setTextSize(3);
  gfx->setTextColor(COL_HOT, COL_BG);
  gfx->setCursor(16, 14);
  gfx->print("WIFI");
  chip(200, 8, 140, 40, "SCAN", false);
  for (int i = 0; i < nScan && i < 4; i++) chip(16, 58 + i * 36, 360, 32, scanSsid[i], !strcmp(scanSsid[i], wifiSsid));
  gfx->fillRoundRect(400, 62, 384, 36, 6, COL_CARD);
  gfx->setTextSize(2);
  gfx->setTextColor(COL_TXT, COL_CARD);
  gfx->setCursor(410, 70);
  gfx->print(editWhich == 1 ? editBuf : (wifiPass[0] ? "password set" : "password"));
  drawKeys(220);
}
static int verPack(const char *s) {
  if (!s || !s[0]) return 0;
  int a = 0, b = 0;
  while (*s && !isdigit((unsigned char)*s)) s++;
  while (*s && isdigit((unsigned char)*s)) a = a * 10 + (*s++ - '0');
  if (*s == '.') s++;
  while (*s && isdigit((unsigned char)*s)) b = b * 10 + (*s++ - '0');
  return a * 100 + b;
}
static void otaTrim(char *s) {
  if (!s) return;
  char *a = s;
  while (*a && isspace((unsigned char)*a)) a++;
  char *e = a + strlen(a);
  while (e > a && isspace((unsigned char)e[-1])) e--;
  *e = 0;
  if (a != s) memmove(s, a, (size_t)(e - a) + 1);
}
static void drawOtaStatus() {
  gfx->fillRect(16, 308, 768, 96, COL_BG);
  gfx->setTextSize(2);
  gfx->setTextColor(COL_MID, COL_BG);
  centre(otaMsg[0] ? otaMsg : "checks GitHub", 400, 316);
  if (otaPct >= 0) {
    int pct = otaPct;
    if (pct < 0) pct = 0;
    if (pct > 100) pct = 100;
    int w = (720 * pct) / 100;
    gfx->drawRect(40, 356, 720, 18, COL_RIM);
    if (w > 0) gfx->fillRect(40, 356, w, 18, COL_HOT);
  }
}
static void drawUpdates() {
  homeChip();
  gfx->setTextSize(3);
  gfx->setTextColor(COL_HOT, COL_BG);
  gfx->setCursor(16, 16);
  gfx->print("UPDATES");
  char line[28];
  snprintf(line, sizeof(line), "version  %s", VER);
  gfx->setTextColor(COL_TXT, COL_BG);
  centre(line, 400, 78);
  gfx->setTextSize(2);
  gfx->setTextColor(COL_MID, COL_BG);
  char link[72];
  snprintf(link, sizeof(link), "https://github.com/%s/%s", GH_USER, GH_REPO);
  centre(link, 400, 122);
  chip(170, 164, 460, 52, "CHECK FOR UPDATES", false);
  chip(170, 232, 460, 52, "INSTALL", otaNewer);
  drawOtaStatus();
  drawFoot();
}
static bool otaGetText(const char *url, char *buf, int cap) {
  if (!buf || cap < 8) return false;
  buf[0] = 0;
  WiFiClientSecure cli;
  cli.setInsecure();
  HTTPClient http;
  http.setFollowRedirects(HTTPC_FORCE_FOLLOW_REDIRECTS);
  http.setTimeout(12000);
  http.setConnectTimeout(8000);
  http.addHeader("User-Agent", "radar-wx/1.0");
  http.addHeader("Accept", "text/plain");
  http.addHeader("Accept-Encoding", "identity");
  if (!http.begin(cli, url)) return false;
  bool ok = false;
  if (http.GET() == 200) {
    String s = http.getString();
    int n = (int)s.length();
    if (n > cap - 1) n = cap - 1;
    if (n > 0) {
      memcpy(buf, s.c_str(), (size_t)n);
      buf[n] = 0;
      ok = true;
    }
  }
  http.end();
  return ok;
}
static void otaCheckGithub() {
  otaNewer = false;
  otaLatest[0] = 0;
  if (WiFi.status() != WL_CONNECTED) {
    strlcpy(otaMsg, "join wifi first", sizeof(otaMsg));
    return;
  }
  char url[180];
  snprintf(url, sizeof(url), "https://raw.githubusercontent.com/%s/%s/main/ota/version.txt", GH_USER, GH_REPO);
  char body[64];
  if (!otaGetText(url, body, sizeof(body))) {
    strlcpy(otaMsg, "could not reach github", sizeof(otaMsg));
    return;
  }
  otaTrim(body);
  if (!body[0] || strlen(body) > 10) {
    strlcpy(otaMsg, "bad version file", sizeof(otaMsg));
    return;
  }
  strlcpy(otaLatest, body, sizeof(otaLatest));
  if (verPack(otaLatest) > verPack(VER)) {
    otaNewer = true;
    snprintf(otaMsg, sizeof(otaMsg), "version  %s  tap INSTALL", otaLatest);
  } else snprintf(otaMsg, sizeof(otaMsg), "already on %s", VER);
}
static void otaFlashGithub() {
  if (WiFi.status() != WL_CONNECTED) {
    strlcpy(otaMsg, "join wifi first", sizeof(otaMsg));
    return;
  }
  if (!otaNewer) {
    strlcpy(otaMsg, "check for updates first", sizeof(otaMsg));
    return;
  }
  if (!esp_ota_get_next_update_partition(NULL)) {
    strlcpy(otaMsg, "no update slot", sizeof(otaMsg));
    return;
  }
  strlcpy(otaMsg, "downloading  do not unplug", sizeof(otaMsg));
  otaPct = 0;
  char url[180];
  snprintf(url, sizeof(url), "https://raw.githubusercontent.com/%s/%s/main/ota/%s", GH_USER, GH_REPO, GH_BIN);
  WiFiClientSecure cli;
  cli.setInsecure();
  HTTPClient http;
  http.setFollowRedirects(HTTPC_FORCE_FOLLOW_REDIRECTS);
  http.setTimeout(180000);
  http.setConnectTimeout(8000);
  http.addHeader("User-Agent", "radar-wx/1.0");
  if (!http.begin(cli, url)) {
    strlcpy(otaMsg, "download fail", sizeof(otaMsg));
    return;
  }
  int code = http.GET();
  int len = http.getSize();
  if (code != 200) {
    http.end();
    strlcpy(otaMsg, "download fail", sizeof(otaMsg));
    return;
  }
  if (!Update.begin(len > 0 ? (size_t)len : UPDATE_SIZE_UNKNOWN)) {
    http.end();
    strlcpy(otaMsg, "flash begin fail", sizeof(otaMsg));
    return;
  }
  WiFiClient *stream = http.getStreamPtr();
  size_t got = 0;
  uint8_t buf[1024];
  while (len <= 0 || got < (size_t)len) {
    int n = 0;
    if (len > 0) n = stream->readBytes(buf, sizeof(buf));
    else {
      int av = stream->available();
      if (av <= 0) {
        if (!http.connected()) break;
        delay(2);
        continue;
      }
      if (av > (int)sizeof(buf)) av = (int)sizeof(buf);
      n = stream->readBytes(buf, av);
    }
    if (n <= 0) {
      if (!http.connected()) break;
      delay(2);
      continue;
    }
    if (Update.write(buf, (size_t)n) != (size_t)n) {
      Update.abort();
      http.end();
      strlcpy(otaMsg, "flash write fail", sizeof(otaMsg));
      return;
    }
    got += (size_t)n;
    if (len > 0) otaPct = (int)((got * 100UL) / (size_t)len);
    delay(3);
  }
  http.end();
  if ((len > 0 && got != (size_t)len) || !Update.end(true)) {
    strlcpy(otaMsg, "download fail", sizeof(otaMsg));
    return;
  }
  otaPct = 100;
  strlcpy(otaMsg, "done  rebooting", sizeof(otaMsg));
  delay(800);
  ESP.restart();
}
static void runOtaJob() {
  otaBusy = true;
  if (otaKind == 1) otaCheckGithub();
  else if (otaKind == 2) otaFlashGithub();
  otaBusy = false;
  if (otaKind != 2) otaPct = -1;
  otaKind = 0;
}
static void askOta(int kind) {
  if (otaBusy || netBusy || netJob) {
    strlcpy(otaMsg, "one moment", sizeof(otaMsg));
    return;
  }
  otaKind = kind;
  otaPct = (kind == 1) ? -1 : 0;
  strlcpy(otaMsg, kind == 1 ? "check for updates" : "starting update", sizeof(otaMsg));
  netJob = NET_OTA;
}
static void drawSet() {
  homeChip();
  gfx->setTextSize(3);
  gfx->setTextColor(COL_HOT, COL_BG);
  gfx->setCursor(16, 14);
  gfx->print("SET");
  chip(40, 80, 220, 64, useC ? "SHOW F" : "SHOW C", false);
  chip(290, 80, 220, 64, stormOn ? "STORMS ON" : "STORMS OFF", stormOn);
  chip(540, 80, 220, 64, showTide ? "TIDES ON" : "TIDES OFF", showTide);
  chip(40, 170, 220, 64, "LOW", blLevel == 0);
  chip(290, 170, 220, 64, "MED", blLevel == 1);
  chip(540, 170, 220, 64, "HIGH", blLevel == 2);
  chip(40, 260, 220, 64, "12 HOUR", !hour24);
  chip(290, 260, 220, 64, "24 HOUR", hour24);
  drawFoot();
}
static void drawMore() {
  homeChip();
  const char *lab[] = {"ALERTS", "QUAKES", "TIDES", "SUN", "PLACE", "WIFI", "SET", "UPDATES"};
  uint16_t stripe[] = {COL_AMB, COL_HOT, rgb(70, 170, 230), COL_HOT, COL_UP, COL_RIM, COL_MID, COL_HOT};
  gfx->setTextSize(3);
  gfx->setTextColor(COL_HOT, COL_BG);
  gfx->setCursor(16, 16);
  gfx->print("MORE");
  for (int i = 0; i < 8; i++) {
    int col = i % 3;
    int row = i / 3;
    int x = 24 + col * 256;
    int y = 80 + row * 100;
    chip(x, y, 240, 72, lab[i], false);
    gfx->fillRect(x + 8, y + 14, 6, 44, stripe[i]);
  }
  drawFoot();
}
static void paintPage() {
  if (page != PG_NOW) gfx->fillRect(0, 0, PW, 420, COL_BG);
  if (page == PG_NOW) {
    gfx->fillRect(0, 0, PW, 420, COL_BG);
    drawNow();
  } else if (page == PG_HOURS) drawHours();
  else if (page == PG_WEEK) drawWeek();
  else if (page == PG_RADAR) drawRadar();
  else if (page == PG_ALERTS) drawAlerts();
  else if (page == PG_QUAKES) drawQuakes();
  else if (page == PG_QUSA) drawQuakeUsa();
  else if (page == PG_QWORLD) drawQuakeWorld();
  else if (page == PG_QFACT) drawQuakeFact();
  else if (page == PG_TODAY) drawToday();
  else if (page == PG_WIND) drawWindPage();
  else if (page == PG_HUM) drawHumPage();
  else if (page == PG_MOON) drawMoonPage();
  else if (page == PG_TIDES) drawTides();
  else if (page == PG_SUN) drawSunPage();
  else if (page == PG_PLACE) drawPlace();
  else if (page == PG_WIFI) drawWifi();
  else if (page == PG_SET) drawSet();
  else if (page == PG_UPDATES) drawUpdates();
  else drawMore();
#if BOARD_FNK43
  settleOnce();
#endif
}
static void openPage(int p) {
  if (!keepBack && page != p) backTo = page;
  keepBack = false;
  page = p;
  if (p == PG_QUSA || p == PG_QWORLD) mapDraws = 0;
#if BOARD_FNK43
  pageBoot = false;
#endif
  gfx->fillScreen(COL_BG);
  paintPage();
}
static void showWeather() {
  if (page == PG_NOW) drawLiveNumbers();
  else if (page == PG_HOURS) drawHours();
  else if (page == PG_WEEK) drawWeek();
  else if (page == PG_TODAY) drawToday();
  else if (page == PG_HUM) drawHumPage();
  else if (page == PG_SUN) drawSunPage();
  else if (page == PG_WIND) drawWindPage();
}
static void serviceFetch() {
  if (bootReady && (int32_t)(millis() - bootReady) < 0) return;
  if (!wifiOk || !placeSet || holdPage() || netBusy || netJob) return;
  uint32_t ms = millis();
  if (!wxOk) {
    if (!packTry || (int32_t)(ms - packTry) >= 15000) {
      packTry = ms;
      netJob = NET_PACK;
    }
    return;
  }
  if (!lastPack || ms - lastPack > 600000UL) { netJob = NET_PACK; return; }
  if (!lastWind || ms - lastWind > 60000UL) { netJob = NET_WIND; return; }
  if (stormOn && page == PG_RADAR && (!lastMap || ms - lastMap > 600000UL)) { netJob = NET_MAP; return; }
  if (!lastAlert || ms - lastAlert > 600000UL) { netJob = NET_ALERT; return; }
  if (!lastQuake || ms - lastQuake > 600000UL) { netJob = NET_QUAKE; return; }
  if (showTide && (!lastTide || ms - lastTide > 600000UL)) { netJob = NET_TIDE; return; }
}
static void stampJob(int j) {
  uint32_t ms = millis();
  if (j == NET_WIND) lastWind = ms;
  else if (j == NET_PACK && wxOk) lastPack = ms;
  else if (j == NET_MAP) lastMap = ms;
  else if (j == NET_ALERT) lastAlert = ms;
  else if (j == NET_QUAKE) lastQuake = ms;
  else if (j == NET_TIDE) lastTide = ms;
}
static void goBack() {
  int p = backTo;
  if (p == page) p = PG_NOW;
  keepBack = true;
  backTo = PG_NOW;
  openPage(p);
}
static void takeNet() {
  if (!netDone) return;
  netDone = false;
  int j = netDoneJob;
  stampJob(j);
  if (j == NET_FIND && page == PG_PLACE) drawPlace();
#if BOARD_FNK43
  if (rgbBus) rgbBus->restartPanel();
#endif
  if (j == NET_OTA && page == PG_UPDATES) drawUpdates();
  if (j == NET_PACK && wxOk) showWeather();
  if (j == NET_WIND && page == PG_NOW) drawWindLine();
  if (j == NET_WIND && page == PG_WIND) drawWindPage();
  if ((j == NET_ALERT || j == NET_QUAKE) && page == PG_NOW) drawAlertBar();
  if (j == NET_ALERT && page == PG_ALERTS) drawAlerts();
  if (j == NET_MAP && page == PG_RADAR) drawRadar();
}
static void netTask(void *) {
  for (;;) {
    int job = netJob;
    if (job) {
      netBusy = true;
      netJob = 0;
      if (job == NET_WIND) pullWind();
      else if (job == NET_PACK) pullPack();
      else if (job == NET_MAP) pullMap();
      else if (job == NET_ALERT) pullAlerts();
      else if (job == NET_QUAKE) pullQuakes();
      else if (job == NET_TIDE) pullTide();
      else if (job == NET_FIND) pullFind();
      else if (job == NET_OTA) runOtaJob();
      netDoneJob = job;
      netDone = true;
      netBusy = false;
    }
    vTaskDelay(pdMS_TO_TICKS(20));
  }
}
static void applyHit(int i) {
  placeSet = true;
  placeLat = hits[i].lat;
  placeLon = hits[i].lon;
  strlcpy(placeName, hits[i].label, sizeof(placeName));
  savePrefs();
  lastPack = lastWind = lastMap = lastAlert = lastQuake = lastTide = 0;
  tideId[0] = 0;
  afterJoin();
  openPage(PG_NOW);
}
static void joinWifi() {
  strlcpy(wifiPass, editBuf, sizeof(wifiPass));
  savePrefs();
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.begin(wifiSsid, wifiPass);
  uint32_t t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 12000) delay(50);
  wifiOk = WiFi.status() == WL_CONNECTED;
  afterJoin();
  if (wifiOk) {
    configTime(0, 0, "pool.ntp.org", "time.nist.gov");
    applyPlaceTz();
    lastPack = 0;
  }
  openPage(PG_NOW);
}
static void onTap(int x, int y) {
  int f = footAt(x, y);
  if (f >= 0 && page != PG_PLACE && page != PG_WIFI) {
    int ids[] = {PG_NOW, PG_HOURS, PG_WEEK, PG_RADAR, PG_MORE};
    openPage(ids[f]);
    return;
  }
  if (page != PG_NOW && homeHit(x, y)) { goBack(); return; }
  if (page == PG_NOW) {
    if (hit(x, y, 12, 6, 787, 51)) {
      int q = freshQuake();
      bool nws = placeSet && nAlerts && (!alertMute[0] || strcmp(alertMute, alerts[0].event));
      if (q >= 0) { qPick = q; openPage(PG_QFACT); return; }
      if (!placeSet) {
        editBuf[0] = 0;
        nHits = 0;
        placeMsg[0] = 0;
        openPage(PG_PLACE);
        return;
      }
      if (nws) { openPage(PG_ALERTS); return; }
      if (nDays || wxOk) { openPage(PG_TODAY); return; }
      openPage(PG_ALERTS);
      return;
    }
    if (hit(x, y, 12, 176, 480, 282)) { openPage(PG_TODAY); return; }
    if (hit(x, y, 12, 292, 240, 346)) { openPage(PG_WIND); return; }
    if (hit(x, y, 252, 292, 480, 346)) { openPage(PG_HUM); return; }
    if (hit(x, y, 12, 354, 240, 408)) { openPage(PG_TODAY); return; }
    if (hit(x, y, 252, 354, 480, 408)) { openPage(PG_MOON); return; }
  }
  if (page == PG_MORE) {
    int ids[] = {PG_ALERTS, PG_QUAKES, PG_TIDES, PG_SUN, PG_PLACE, PG_WIFI, PG_SET, PG_UPDATES};
    for (int i = 0; i < 8; i++) {
      int col = i % 3, row = i / 3;
      int x0 = 24 + col * 256, y0 = 80 + row * 100;
      if (hit(x, y, x0, y0, x0 + 240, y0 + 72)) {
        if (ids[i] == PG_PLACE) { editBuf[0] = 0; nHits = 0; placeMsg[0] = 0; }
        if (ids[i] == PG_WIFI) { editWhich = 1; editBuf[0] = 0; }
        openPage(ids[i]);
        return;
      }
    }
    return;
  }
  if (page == PG_UPDATES) {
    if (hit(x, y, 170, 164, 630, 216)) { askOta(1); drawOtaStatus(); return; }
    if (hit(x, y, 170, 232, 630, 284)) { askOta(2); drawOtaStatus(); return; }
    return;
  }
  if (page == PG_QUAKES && hit(x, y, 200, 8, 340, 52)) { openPage(PG_QUSA); return; }
  if (page == PG_QUAKES && hit(x, y, 350, 8, 520, 52)) { openPage(PG_QWORLD); return; }
  if ((page == PG_QUSA || page == PG_QWORLD) && hit(x, y, 16, 8, 136, 52)) { openPage(PG_QUAKES); return; }
  if (page == PG_QUSA && hit(x, y, 146, 8, 296, 52)) { openPage(PG_QWORLD); return; }
  if (page == PG_QWORLD && hit(x, y, 146, 8, 266, 52)) { openPage(PG_QUSA); return; }
  if (page == PG_QUSA || page == PG_QWORLD) {
    int id = dotAt(x, y);
    if (id >= 0) {
      qPick = id;
      openPage(PG_QFACT);
      return;
    }
  }
  if (page == PG_ALERTS && hit(x, y, 16, 8, 176, 52)) {
    int q = freshQuake();
    if (q >= 0) quakeMuteWhen = quakes[q].when;
    if (nAlerts) strlcpy(alertMute, alerts[0].event, sizeof(alertMute));
    savePrefs();
    openPage(PG_NOW);
    return;
  }
  if (page == PG_SET) {
    if (hit(x, y, 40, 80, 260, 144)) useC = !useC;
    else if (hit(x, y, 290, 80, 510, 144)) { stormOn = !stormOn; if (stormOn) lastMap = 0; }
    else if (hit(x, y, 540, 80, 760, 144)) { showTide = !showTide; if (showTide) lastTide = 0; }
    else if (hit(x, y, 40, 170, 260, 234)) blLevel = 0;
    else if (hit(x, y, 290, 170, 510, 234)) blLevel = 1;
    else if (hit(x, y, 540, 170, 760, 234)) blLevel = 2;
    else if (hit(x, y, 40, 260, 260, 324)) hour24 = false;
    else if (hit(x, y, 290, 260, 510, 324)) hour24 = true;
    else return;
    savePrefs();
    cols();
    openPage(PG_SET);
    return;
  }
  if (page == PG_PLACE) {
    for (int i = 0; i < nHits; i++) {
      if (hit(x, y, 16, 106 + i * 36, 516, 138 + i * 36)) { applyHit(i); return; }
    }
    if (hit(x, y, 556, 414, 784, 454)) {
      if (editBuf[0] && !netBusy) netJob = NET_FIND;
      placeMsg[0] = 0;
      drawPlace();
      return;
    }
    char typed = 0;
    if (keyPress(x, y, 250, &typed)) drawPlace();
    return;
  }
  if (page == PG_WIFI) {
    if (hit(x, y, 200, 8, 340, 48)) {
#if BOARD_FNK43
      if (rgbBus) rgbBus->restartPanel();
#endif
      scanBusy = true;
      scanWas = true;
      WiFi.mode(WIFI_STA);
      WiFi.scanNetworks(true);
      return;
    }
    for (int i = 0; i < nScan && i < 4; i++) {
      if (hit(x, y, 16, 58 + i * 36, 376, 90 + i * 36)) {
        strlcpy(wifiSsid, scanSsid[i], sizeof(wifiSsid));
        editWhich = 1;
        editBuf[0] = 0;
        drawWifi();
        return;
      }
    }
    if (hit(x, y, 556, 384, 784, 424)) {
      if (wifiSsid[0]) joinWifi();
      return;
    }
    char typed = 0;
    if (keyPress(x, y, 220, &typed)) drawWifi();
  }
}
static void pollScan() {
  if (!scanBusy) return;
  int n = WiFi.scanComplete();
  if (n < 0) return;
  scanBusy = false;
  nScan = n > 8 ? 8 : n;
  for (int i = 0; i < nScan; i++) strlcpy(scanSsid[i], WiFi.SSID(i).c_str(), 32);
  WiFi.scanDelete();
#if BOARD_FNK43
  if (scanWas && rgbBus) rgbBus->restartPanel();
#endif
  scanWas = false;
  if (page == PG_WIFI) drawWifi();
}
static void watchClock() {
  time_t now;
  if (!liveClock(&now)) return;
  struct tm t;
  localtime_r(&now, &t);
  if (seenDay < 0) seenDay = t.tm_yday;
  else if (t.tm_yday != seenDay) {
    seenDay = t.tm_yday;
    lastPack = lastWind = lastMap = lastAlert = lastQuake = lastTide = 0;
  }
  if (placeTz[0] && (!lastTz || millis() - lastTz > 3600000UL)) {
    applyPlaceTz();
    lastTz = millis();
  }
  int m = t.tm_hour * 60 + t.tm_min;
  if (netBusy || netJob) return;
  if (page == PG_NOW && m != shownMin) {
    drawClockBlock();
    if (sunRiseMin >= 0 && sunSetMin > sunRiseMin) drawSunArc(492, 58, 296, 350);
  }
}

void setup() {
  Serial.begin(115200);
  loadPrefs();
  cols();
  applyPlaceTz();
#if BOARD_WS7
  boardIoBegin();
  rgbBus = new Arduino_ESP32RGBPanel(
      5, 3, 46, 7,
      1, 2, 42, 41, 40,
      39, 0, 45, 48, 47, 21,
      14, 38, 18, 17, 10,
      0, 8, 4, 8,
      0, 8, 4, 8,
      1, 12500000, false, 0, 0, 800 * 10);
  gfx = new Arduino_RGB_Display(PW, PH, rgbBus, 0, true);
  gfx->begin();
#else
  pinMode(GFX_BL, OUTPUT);
  digitalWrite(GFX_BL, HIGH);
  SPI.begin(TOUCH_SCK, TOUCH_MISO, TOUCH_MOSI, TOUCH_CS);
  ts.begin();
  ts.setRotation(0);
  rgbBus = new Arduino_ESP32RGBPanel(
      PIN_DE, PIN_VSYNC, PIN_HSYNC, PIN_PCLK,
      45, 48, 47, 21, 14,
      5, 6, 7, 15, 16, 4,
      8, 3, 46, 9, 1,
      0, 8, 4, 43,
      0, 8, 4, 12,
      1, 9000000, false, 0, 0, 272 * 20);
  panel = new Arduino_RGB_Display(LCD_W, LCD_H, rgbBus, 2, true);
  panel->begin();
  skyGfx.panel = panel;
#endif
  gfx->setTextWrap(false);
  xTaskCreatePinnedToCore(netTask, "radwx", 40960, nullptr, 1, nullptr, 0);
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  if (wifiSsid[0]) {
    gfx->fillScreen(COL_BG);
    gfx->setTextColor(COL_TXT, COL_BG);
    gfx->setTextSize(3);
    centre("linking", 400, 220);
    WiFi.begin(wifiSsid, wifiPass);
    uint32_t t0 = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - t0 < 15000) delay(50);
    wifiOk = WiFi.status() == WL_CONNECTED;
    afterJoin();
    openPage(wifiOk ? PG_NOW : PG_WIFI);
  } else {
#if BOARD_FNK43
    afterJoin();
#endif
    openPage(PG_WIFI);
#if BOARD_WS7
    afterJoin();
    openPage(PG_WIFI);
#endif
  }
  bootReady = millis() + 3000;
}
static bool clockAsked = false;
void loop() {
  if (wifiOk && !clockAsked && bootReady && (int32_t)(millis() - bootReady) >= 0) {
    clockAsked = true;
    configTime(0, 0, "pool.ntp.org", "time.nist.gov");
    applyPlaceTz();
  }
  pollScan();
  watchClock();
  takeNet();
  serviceFetch();
  if (!jpgBusy && mapDraws < 3 && ((page == PG_QWORLD && !worldFb) || (page == PG_QUSA && !usaFb))) {
    mapDraws++;
    if (page == PG_QWORLD) drawQuakeWorld();
    else drawQuakeUsa();
  }
  if (page == PG_UPDATES && otaBusy && millis() - lastOtaDraw > 400) {
    lastOtaDraw = millis();
    drawOtaStatus();
  }
  int x, y;
  int n = readTouch(&x, &y);
  if (n < 1) touchDown = false;
  else if (!touchDown && millis() - lastTap > 180) {
    touchDown = true;
    lastTap = millis();
    onTap(x, y);
  }
  delay(8);
}
