#pragma once
#include <pebble.h>
#include "sidebar_widgets.h"

#define CURRENT_SETTINGS_VERSION 8

// persistent storage keys
#define SETTINGS_PERSIST_KEY 100
#define SETTINGS_VERSION_PERSIST_KEY 4

#define FONT_SETTING_DEFAULT 0
#define FONT_SETTING_LECO    1
#define FONT_SETTING_BOLD    2
#define FONT_SETTING_BOLD_H  3
#define FONT_SETTING_BOLD_M  4

typedef enum {
  NO_VIBE = 0,
  VIBE_EVERY_HOUR = 1,
  VIBE_EVERY_HALF_HOUR = 2
} VibeIntervalType;

// Settings struct -- note, all new settings should ALWAYS be added to the bottom
typedef struct {
  // color settings
  GColor timeColor;
  GColor timeBgColor;
  GColor sidebarColor;
  GColor sidebarTextColor;

  // general settings
  uint8_t languageId;
  bool showLeadingZero;
  uint8_t clockFontId;
  uint8_t shadow;

  // vibration settings
  bool btVibe;
  VibeIntervalType hourlyVibe;

  // sidebar settings
  SidebarWidgetType widgets[3];
  bool sidebarOnLeft;
  bool useLargeFonts;
  bool activateDisconnectIcon;
  
  // weather widget settings
  bool useMetric;

  // battery meter widget settings
  bool showBatteryPct;
  bool disableAutobattery;

  // alt tz widget settings
  char altclockName[8];
  int altclockOffset;

  // health widget Settings
  bool healthUseDistance;
  bool healthUseRestfulSleep;
  char decimalSeparator;

  // dynamic theme settings
  bool dynamicThemeEnabled;
  bool enableNightTheme;
  bool enableQuietTheme;
  bool enableLowBattTheme;
  uint8_t lowBattThreshold; // percent

  GColor nightTimeColor, nightBgColor, nightSidebarColor, nightSidebarTextColor;
  GColor quietTimeColor, quietBgColor, quietSidebarColor, quietSidebarTextColor;
  GColor lowBattTimeColor, lowBattBgColor, lowBattSidebarColor, lowBattSidebarTextColor;

  uint16_t sunriseMinute, sunsetMinute; // minutes since local midnight
} Settings;

// Dynamic settings (calculated at runtime based on currently-selected widgets)
typedef struct {
  bool disableWeather;
  bool updateScreenEverySecond;
  bool enableAutoBatteryWidget;
  bool enableBeats;
  bool enableAltTimeZone;

  GColor iconFillColor;
  GColor iconStrokeColor;

  // currently-active theme colors (day palette unless a theme trigger overrides it)
  GColor activeTimeColor;
  GColor activeBgColor;
  GColor activeSidebarColor;
  GColor activeSidebarTextColor;
} DynamicSettings;

// Snapshot of the Settings struct as it existed at version 7 (pre dynamic-theme fields).
// Used only to migrate v7-format persisted data (already in the "new" non-bit-packed layout)
// into the current Settings struct. Do NOT modify this to match new Settings changes.
typedef struct {
  GColor timeColor;
  GColor timeBgColor;
  GColor sidebarColor;
  GColor sidebarTextColor;

  uint8_t languageId;
  bool showLeadingZero;
  uint8_t clockFontId;
  uint8_t shadow;

  bool btVibe;
  VibeIntervalType hourlyVibe;

  SidebarWidgetType widgets[3];
  bool sidebarOnLeft;
  bool useLargeFonts;
  bool activateDisconnectIcon;

  bool useMetric;

  bool showBatteryPct;
  bool disableAutobattery;

  char altclockName[8];
  int altclockOffset;

  bool healthUseDistance;
  bool healthUseRestfulSleep;
  char decimalSeparator;
} SettingsV7;

// Legacy packed settings struct
// this is now deprecated, and will be removed in the next version
typedef struct {
  GColor timeColor;
  GColor timeBgColor;
  GColor sidebarColor;
  GColor sidebarTextColor;

  // general settings
  uint8_t languageId;
  uint8_t showLeadingZero:1;
  uint8_t clockFontId:7;

  // vibration settings
  uint8_t btVibe:1;
  int8_t hourlyVibe:7;

  // sidebar settings
  uint8_t widgets[3];
  uint8_t sidebarOnLeft:1;
  uint8_t useLargeFonts:1;

  // weather widget settings
  uint8_t useMetric:1;

  // battery meter widget settings
  uint8_t showBatteryPct:1;
  uint8_t disableAutobattery:1;

  // health widget Settings
  uint8_t healthUseDistance:1;
  uint8_t healthUseRestfulSleep:1;
  char decimalSeparator;

  // alt tz widget settings
  char altclockName[8];
  int8_t altclockOffset;

  // bluetooth disconnection icon
  int8_t activateDisconnectIcon:1;
} LegacyStoredSettings;

extern Settings settings;
extern DynamicSettings dynamicSettings;

void Settings_init();
void Settings_deinit();
void Settings_loadFromStorage();
void Settings_saveToStorage();
void Settings_updateDynamicSettings();
