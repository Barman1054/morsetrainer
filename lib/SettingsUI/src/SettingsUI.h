#pragma once

#include <Arduino.h>

class Display;

class SettingsUI {
public:
  SettingsUI();

  void load();
  void showMenu(Display& display, uint8_t upPin, uint8_t downPin, uint8_t setPin);

  char exerciseMode;
  bool sendWholeWord;
  int wordLength;
  int morseWpm;
  int startlevel;
  int kochlevel;
  int aantalKarakters;

private:
  uint8_t menuSettingCount() const;
  uint8_t menuSettingAt(uint8_t menuIndex) const;
  String settingLabel(uint8_t setting) const;
  String settingValueText(uint8_t setting, int value) const;
  int settingValue(uint8_t setting) const;
  int minimumValue(uint8_t setting) const;
  int maximumValue(uint8_t setting) const;
  int adjustedValue(uint8_t setting, int value, int direction) const;
  bool saveValue(uint8_t setting, int value);
  bool resetToDefaults();
  void drawMainMenu(Display& display, uint8_t selected) const;
  void drawEditor(Display& display, uint8_t selected, int value) const;
};
