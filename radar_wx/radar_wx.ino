/*
  Weather radar display. Version 1.0.
  Freenove 4.3 inch, 480x272. Drawing is 800x480, scaled onto this panel.
  Clock 9000000. Bounce 272 * 20.
  Backlight GPIO 2 stays high. The panel restarts after Wi-Fi and after a download.
  Own prefs name radwx43.
  CHECK and INSTALL use https://github.com/stefi01/weather-radar-4-3-inch-display
  CHECK reads ota/version.txt. That file is only a few bytes. Keep the short reply.
  INSTALL reads ota/radar_43.bin. This is not the 7 inch page.
*/
#define BOARD_FNK43 1
#include "radar_app.h"
