#include <pebble.h>
#include <string.h>
#include "settings.h"

Settings settings;
DynamicSettings dynamicSettings;

void Settings_init() {
  Settings_loadFromStorage();
}

void Settings_deinit() {
  Settings_saveToStorage();
}

void Settings_loadFromStorage() {
  APP_LOG(APP_LOG_LEVEL_INFO, "Loading settings from storage.");
  // Set defaults
  settings.timeBgColor = GColorBlack;
  settings.sidebarTextColor = GColorBlack;

#ifdef PBL_COLOR
  settings.timeColor = GColorOrange;
  settings.sidebarColor = GColorOrange;
#else
  settings.timeColor = GColorWhite;
  settings.sidebarColor = GColorWhite;
#endif

  settings.widgets[0] = WEATHER_CURRENT;
  settings.widgets[1] = EMPTY;
  settings.widgets[2] = DATE;

  settings.activateDisconnectIcon = true;
  strncpy(settings.altclockName, "ALT", sizeof(settings.altclockName));
  settings.altclockOffset = 0;
  settings.decimalSeparator = '.';
  settings.showBatteryPct = true;
  settings.sidebarOnLeft = false;

  // dynamic theme defaults (feature is opt-in via dynamicThemeEnabled)
  settings.dynamicThemeEnabled = false;
  settings.enableNightTheme = true;
  settings.enableQuietTheme = true;
  settings.enableLowBattTheme = true;
  settings.lowBattThreshold = 20;

  settings.nightTimeColor = GColorWhite;
  settings.nightBgColor = GColorBlack;
  settings.nightSidebarColor = GColorOxfordBlue;
  settings.nightSidebarTextColor = GColorWhite;

  settings.quietTimeColor = GColorLightGray;
  settings.quietBgColor = GColorBlack;
  settings.quietSidebarColor = GColorImperialPurple;
  settings.quietSidebarTextColor = GColorWhite;

  settings.lowBattTimeColor = GColorRed;
  settings.lowBattBgColor = GColorBlack;
  settings.lowBattSidebarColor = GColorFolly;
  settings.lowBattSidebarTextColor = GColorWhite;

  // plausible fallback range until the first weather-driven sunrise/sunset update arrives
  settings.sunriseMinute = 360;  // 06:00
  settings.sunsetMinute = 1200;  // 20:00

  // to correct settings migration bug (settings key v6), we must do another migration (nooooooooooo)
  if (persist_exists(SETTINGS_PERSIST_KEY)) {
    int version = 0;

    if (persist_exists(SETTINGS_VERSION_PERSIST_KEY)) {
      version = persist_read_int(SETTINGS_VERSION_PERSIST_KEY);

      if (version < 7) {
        LegacyStoredSettings s;
        persist_read_data(SETTINGS_PERSIST_KEY, &s, sizeof(s));

        // Do a field-by-field copy to migrate settings.
        settings.timeColor = s.timeColor;
        settings.timeBgColor = s.timeBgColor;
        settings.sidebarColor = s.sidebarColor;
        settings.sidebarTextColor = s.sidebarTextColor;
        settings.languageId = s.languageId;
        settings.showLeadingZero = s.showLeadingZero;
        settings.clockFontId = s.clockFontId;
        settings.btVibe = s.btVibe;
        settings.hourlyVibe = s.hourlyVibe;
        settings.widgets[0] = s.widgets[0];
        settings.widgets[1] = s.widgets[1];
        settings.widgets[2] = s.widgets[2];
        settings.sidebarOnLeft = s.sidebarOnLeft;
        settings.useLargeFonts = s.useLargeFonts;
        settings.useMetric = s.useMetric;
        settings.showBatteryPct = s.showBatteryPct;
        settings.disableAutobattery = s.disableAutobattery;
        strncpy(settings.altclockName, s.altclockName, sizeof(settings.altclockName));
        settings.altclockOffset = s.altclockOffset;
        settings.healthUseDistance = s.healthUseDistance;
        settings.healthUseRestfulSleep = s.healthUseRestfulSleep;
        settings.decimalSeparator = s.decimalSeparator;
        settings.activateDisconnectIcon = s.activateDisconnectIcon;
        // shadow setting is new, default to 0
        settings.shadow = 0;

        // re-save in current format
        Settings_saveToStorage();
      } else if (version < CURRENT_SETTINGS_VERSION) {
        // v7 data is already in the "new" (non-bit-packed) Settings layout, just without the
        // dynamic-theme fields appended in v8 -- read it into the matching-size v7 snapshot
        // struct and copy field-by-field, so the trailing new fields keep the defaults set above.
        SettingsV7 s;
        persist_read_data(SETTINGS_PERSIST_KEY, &s, sizeof(s));

        settings.timeColor = s.timeColor;
        settings.timeBgColor = s.timeBgColor;
        settings.sidebarColor = s.sidebarColor;
        settings.sidebarTextColor = s.sidebarTextColor;
        settings.languageId = s.languageId;
        settings.showLeadingZero = s.showLeadingZero;
        settings.clockFontId = s.clockFontId;
        settings.shadow = s.shadow;
        settings.btVibe = s.btVibe;
        settings.hourlyVibe = s.hourlyVibe;
        settings.widgets[0] = s.widgets[0];
        settings.widgets[1] = s.widgets[1];
        settings.widgets[2] = s.widgets[2];
        settings.sidebarOnLeft = s.sidebarOnLeft;
        settings.useLargeFonts = s.useLargeFonts;
        settings.activateDisconnectIcon = s.activateDisconnectIcon;
        settings.useMetric = s.useMetric;
        settings.showBatteryPct = s.showBatteryPct;
        settings.disableAutobattery = s.disableAutobattery;
        strncpy(settings.altclockName, s.altclockName, sizeof(settings.altclockName));
        settings.altclockOffset = s.altclockOffset;
        settings.healthUseDistance = s.healthUseDistance;
        settings.healthUseRestfulSleep = s.healthUseRestfulSleep;
        settings.decimalSeparator = s.decimalSeparator;

        // re-save in current (v8) format
        Settings_saveToStorage();
      } else {
        // current-version settings: load directly via single persist read
        persist_read_data(SETTINGS_PERSIST_KEY, &settings, sizeof(settings));
        settings.altclockName[sizeof(settings.altclockName)-1] = '\0';
      }
    }
  }

  Settings_updateDynamicSettings();
}

void Settings_saveToStorage() {
  APP_LOG(APP_LOG_LEVEL_INFO, "Saving settings to storage.");
  Settings_updateDynamicSettings();

  // We're limited to 256 bytes, so make sure that settings fits
  _Static_assert(sizeof(Settings) <= PERSIST_DATA_MAX_LENGTH, "Warning: settings struct is too large!");
  // APP_LOG(APP_LOG_LEVEL_DEBUG, "Current settings size %d", sizeof(settings));

  // Write the data
  persist_write_data(SETTINGS_PERSIST_KEY, &settings, sizeof(settings));
  persist_write_int(SETTINGS_VERSION_PERSIST_KEY, CURRENT_SETTINGS_VERSION);
}

void Settings_updateDynamicSettings() {
  dynamicSettings.disableWeather = false;
  dynamicSettings.updateScreenEverySecond = false;
  dynamicSettings.enableAutoBatteryWidget = true;
  dynamicSettings.enableBeats = false;
  dynamicSettings.enableAltTimeZone = false;

  for(int i = 0; i < 3; i++) {
    // if there are any weather widgets, enable weather checking
    if(settings.widgets[i] == WEATHER_CURRENT ||
       settings.widgets[i] == WEATHER_FORECAST_TODAY ||
       settings.widgets[i] == WEATHER_UV_INDEX) {
      dynamicSettings.disableWeather = false;
    }

    // if any widget is "seconds", we'll need to update the sidebar every second
    if(settings.widgets[i] == SECONDS) {
      dynamicSettings.updateScreenEverySecond = true;
    }

    // if any widget is "battery", disable the automatic battery indication
    if(settings.widgets[i] == BATTERY_METER) {
      dynamicSettings.enableAutoBatteryWidget = false;
    }

    // if any widget is "beats", enable the beats calculation
    if(settings.widgets[i] == BEATS) {
      dynamicSettings.enableBeats = true;
    }

    // if any widget is "alt_time_zone", enable the alternative time calculation
    if(settings.widgets[i] == ALT_TIME_ZONE) {
      dynamicSettings.enableAltTimeZone = true;
    }
  }

  // resolve which theme palette is currently active (fixed priority:
  // low battery > quiet time > night/day), and fall back to the Day palette
  // (settings.timeColor/timeBgColor/sidebarColor/sidebarTextColor) otherwise
  dynamicSettings.activeTimeColor = settings.timeColor;
  dynamicSettings.activeBgColor = settings.timeBgColor;
  dynamicSettings.activeSidebarColor = settings.sidebarColor;
  dynamicSettings.activeSidebarTextColor = settings.sidebarTextColor;

  if(settings.dynamicThemeEnabled) {
    if(settings.enableLowBattTheme &&
       battery_state_service_peek().charge_percent <= settings.lowBattThreshold) {
      dynamicSettings.activeTimeColor = settings.lowBattTimeColor;
      dynamicSettings.activeBgColor = settings.lowBattBgColor;
      dynamicSettings.activeSidebarColor = settings.lowBattSidebarColor;
      dynamicSettings.activeSidebarTextColor = settings.lowBattSidebarTextColor;
    } else if(settings.enableQuietTheme && quiet_time_is_active()) {
      dynamicSettings.activeTimeColor = settings.quietTimeColor;
      dynamicSettings.activeBgColor = settings.quietBgColor;
      dynamicSettings.activeSidebarColor = settings.quietSidebarColor;
      dynamicSettings.activeSidebarTextColor = settings.quietSidebarTextColor;
    } else if(settings.enableNightTheme) {
      time_t now = time(NULL);
      struct tm *t = localtime(&now);
      int nowMinute = t->tm_hour * 60 + t->tm_min;
      bool isDaytime = (nowMinute >= settings.sunriseMinute && nowMinute < settings.sunsetMinute);

      if(!isDaytime) {
        dynamicSettings.activeTimeColor = settings.nightTimeColor;
        dynamicSettings.activeBgColor = settings.nightBgColor;
        dynamicSettings.activeSidebarColor = settings.nightSidebarColor;
        dynamicSettings.activeSidebarTextColor = settings.nightSidebarTextColor;
      }
    }
  }

  // if the active sidebar color is black, use inverted colors for icons
  if(gcolor_equal(dynamicSettings.activeSidebarColor, GColorBlack)) {
    dynamicSettings.iconFillColor = GColorBlack;
    dynamicSettings.iconStrokeColor = dynamicSettings.activeSidebarTextColor;
  } else {
    dynamicSettings.iconFillColor = GColorWhite;
    dynamicSettings.iconStrokeColor = GColorBlack;
  }
}
