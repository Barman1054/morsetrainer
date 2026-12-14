#include "SettingsUI.h"

#include "Display.h"
#include "Koch.h"
#include <Preferences.h>

namespace {
enum Setting : uint8_t {
  exerciseModeSetting,
  sendWholeWordSetting,
  wordLengthSetting,
  morseWpmSetting,
  startLevelSetting,
  kochLevelSetting,
  characterCountSetting,
  defaultsSetting
};

constexpr char defaultExerciseMode = 'w';
constexpr bool defaultSendWholeWord = false;
constexpr int defaultWordLength = 3;
constexpr int defaultMorseWpm = 15;
constexpr int defaultStartLevel = 0;
constexpr int defaultKochLevel = 2;
constexpr int defaultCharacterCount = 3;

bool buttonPressed(uint8_t pin) {
  if (digitalRead(pin) != LOW) {
    return false;
  }
  delay(20);
  if (digitalRead(pin) != LOW) {
    return false;
  }
  while (digitalRead(pin) == LOW) {
    delay(1);
  }
  return true;
}
}

SettingsUI::SettingsUI()
    : exerciseMode(defaultExerciseMode),
      sendWholeWord(defaultSendWholeWord),
      wordLength(defaultWordLength),
      morseWpm(defaultMorseWpm),
      startlevel(defaultStartLevel),
      kochlevel(defaultKochLevel),
      aantalKarakters(defaultCharacterCount) {}

void SettingsUI::load() {
  Preferences preferences;
  if (!preferences.begin("morse", false)) {
    Serial.println("Instellingenopslag openen mislukt");
    return;
  }

  const char storedExerciseMode = preferences.getChar("mode", exerciseMode);
  const bool storedSendWholeWord =
      preferences.getBool("whole", sendWholeWord);
  const int storedWordLength = preferences.getInt("wordlen", wordLength);
  const int storedMorseWpm = preferences.getInt("wpm", morseWpm);
  const int storedStartLevel = preferences.getInt("start", startlevel);
  const int storedKochLevel = preferences.getInt("koch", kochlevel);
  const int storedCharacterCount =
      preferences.getInt("chars", aantalKarakters);
  preferences.end();

  if ((storedExerciseMode != 'w' && storedExerciseMode != 'k') ||
      storedWordLength < 3 || storedWordLength > 5 ||
      storedMorseWpm < 10 || storedMorseWpm > 18 ||
      storedStartLevel < 0 || storedStartLevel >= storedKochLevel ||
      storedKochLevel < 2 || storedKochLevel > Koch::maxLevel ||
      storedCharacterCount < 2 || storedCharacterCount > Koch::maxChars) {
    Serial.println("Ongeldige opgeslagen instellingen; standaardwaarden gebruikt");
    return;
  }

  exerciseMode = storedExerciseMode;
  sendWholeWord = storedSendWholeWord;
  wordLength = storedWordLength;
  morseWpm = storedMorseWpm;
  startlevel = storedStartLevel;
  kochlevel = storedKochLevel;
  aantalKarakters = storedCharacterCount;
}

uint8_t SettingsUI::menuSettingCount() const {
  return exerciseMode == 'w' ? 5 : 7;
}

uint8_t SettingsUI::menuSettingAt(uint8_t menuIndex) const {
  if (menuIndex == 0) {
    return exerciseModeSetting;
  }
  if (menuIndex == 1) {
    return morseWpmSetting;
  }

  if (exerciseMode == 'w') {
    switch (menuIndex) {
      case 2: return sendWholeWordSetting;
      case 3: return wordLengthSetting;
      case 4: return defaultsSetting;
      default: return UINT8_MAX;
    }
  }

  switch (menuIndex) {
    case 2: return sendWholeWordSetting;
    case 3: return kochLevelSetting;
    case 4: return startLevelSetting;
    case 5: return characterCountSetting;
    case 6: return defaultsSetting;
    default: return UINT8_MAX;
  }
}

String SettingsUI::settingLabel(uint8_t setting) const {
  switch (setting) {
    case exerciseModeSetting: return "Modus";
    case sendWholeWordSetting: return "Hele woord";
    case wordLengthSetting: return "Woordlengte";
    case morseWpmSetting: return "Morse WPM";
    case startLevelSetting: return "Startlevel";
    case kochLevelSetting: return "Level";
    case characterCountSetting: return "Aantal chars";
    case defaultsSetting: return "Defaults";
    default: return "";
  }
}

String SettingsUI::settingValueText(uint8_t setting, int value) const {
  if (setting == exerciseModeSetting) {
    return value == 0 ? "woord ('w')" : "Koch ('k')";
  }
  if (setting == sendWholeWordSetting) {
    return value == 0 ? "uit" : "aan";
  }
  if (setting == defaultsSetting) {
    return "";
  }
  return String(value);
}

int SettingsUI::settingValue(uint8_t setting) const {
  switch (setting) {
    case exerciseModeSetting: return exerciseMode == 'w' ? 0 : 1;
    case sendWholeWordSetting: return sendWholeWord ? 1 : 0;
    case wordLengthSetting: return wordLength;
    case morseWpmSetting: return morseWpm;
    case startLevelSetting: return startlevel;
    case kochLevelSetting: return kochlevel;
    case characterCountSetting: return aantalKarakters;
    default: return 0;
  }
}

int SettingsUI::minimumValue(uint8_t setting) const {
  switch (setting) {
    case wordLengthSetting: return 3;
    case morseWpmSetting: return 10;
    case startLevelSetting: return 0;
    case kochLevelSetting: return startlevel + 1 > 2 ? startlevel + 1 : 2;
    case characterCountSetting: return 2;
    default: return 0;
  }
}

int SettingsUI::maximumValue(uint8_t setting) const {
  switch (setting) {
    case exerciseModeSetting:
    case sendWholeWordSetting: return 1;
    case wordLengthSetting: return 5;
    case morseWpmSetting: return 20;
    case startLevelSetting: return kochlevel - 1;
    case kochLevelSetting: return Koch::maxLevel;
    case characterCountSetting: return Koch::maxChars;
    default: return 0;
  }
}

int SettingsUI::adjustedValue(uint8_t setting, int value, int direction) const {
  const int minimum = minimumValue(setting);
  const int maximum = maximumValue(setting);
  value += direction;
  if (value > maximum) {
    return minimum;
  }
  if (value < minimum) {
    return maximum;
  }
  return value;
}

bool SettingsUI::saveValue(uint8_t setting, int value) {
  if (settingValue(setting) == value) {
    return true;
  }

  Preferences preferences;
  if (!preferences.begin("morse", false)) {
    Serial.println("Instellingenopslag openen mislukt");
    return false;
  }

  size_t written = 0;
  switch (setting) {
    case exerciseModeSetting:
      written = preferences.putChar("mode", value == 0 ? 'w' : 'k');
      break;
    case sendWholeWordSetting: written = preferences.putBool("whole", value != 0); break;
    case wordLengthSetting: written = preferences.putInt("wordlen", value); break;
    case morseWpmSetting: written = preferences.putInt("wpm", value); break;
    case startLevelSetting: written = preferences.putInt("start", value); break;
    case kochLevelSetting: written = preferences.putInt("koch", value); break;
    case characterCountSetting: written = preferences.putInt("chars", value); break;
    default:
      preferences.end();
      Serial.println("Ongeldige instellingenkeuze");
      return false;
  }
  preferences.end();

  const size_t expectedBytes =
      setting == exerciseModeSetting || setting == sendWholeWordSetting
          ? 1
          : sizeof(int);
  if (written != expectedBytes) {
    Serial.println("Instelling opslaan mislukt");
    return false;
  }

  switch (setting) {
    case exerciseModeSetting: exerciseMode = value == 0 ? 'w' : 'k'; break;
    case sendWholeWordSetting: sendWholeWord = value != 0; break;
    case wordLengthSetting: wordLength = value; break;
    case morseWpmSetting: morseWpm = value; break;
    case startLevelSetting: startlevel = value; break;
    case kochLevelSetting: kochlevel = value; break;
    case characterCountSetting: aantalKarakters = value; break;
  }
  return true;
}

bool SettingsUI::resetToDefaults() {
  Preferences preferences;
  if (!preferences.begin("morse", false)) {
    Serial.println("Instellingenopslag openen mislukt");
    return false;
  }

  const size_t modeWritten =
      preferences.putChar("mode", defaultExerciseMode);
  const size_t wholeWordWritten =
      preferences.putBool("whole", defaultSendWholeWord);
  const size_t wordLengthWritten =
      preferences.putInt("wordlen", defaultWordLength);
  const size_t morseWpmWritten =
      preferences.putInt("wpm", defaultMorseWpm);
  const size_t startLevelWritten =
      preferences.putInt("start", defaultStartLevel);
  const size_t kochLevelWritten =
      preferences.putInt("koch", defaultKochLevel);
  const size_t characterCountWritten =
      preferences.putInt("chars", defaultCharacterCount);
  preferences.end();

  if (modeWritten != sizeof(defaultExerciseMode) ||
      wholeWordWritten != sizeof(defaultSendWholeWord) ||
      wordLengthWritten != sizeof(defaultWordLength) ||
      morseWpmWritten != sizeof(defaultMorseWpm) ||
      startLevelWritten != sizeof(defaultStartLevel) ||
      kochLevelWritten != sizeof(defaultKochLevel) ||
      characterCountWritten != sizeof(defaultCharacterCount)) {
    Serial.println("Standaardinstellingen opslaan mislukt");
    return false;
  }

  exerciseMode = defaultExerciseMode;
  sendWholeWord = defaultSendWholeWord;
  wordLength = defaultWordLength;
  morseWpm = defaultMorseWpm;
  startlevel = defaultStartLevel;
  kochlevel = defaultKochLevel;
  aantalKarakters = defaultCharacterCount;
  return true;
}

void SettingsUI::drawMainMenu(Display& display, uint8_t selected) const {
  display.clear();
  display.setTextSize(1);
  display.setTextColor(TFT_YELLOW);
  display.setCursor(0, 0);
  display.print("Instellingen");

  const uint8_t count = menuSettingCount();
  for (uint8_t i = 0; i < count; ++i) {
    const uint8_t setting = menuSettingAt(i);
    display.setTextColor(i == selected ? TFT_YELLOW : TFT_WHITE);
    display.setCursor(0, 16 + i * 15);
    String line = String(i == selected ? "> " : "  ") + settingLabel(setting);
    if (setting != defaultsSetting) {
      line += ": " + settingValueText(setting, settingValue(setting));
    }
    display.print(line);
  }
}

void SettingsUI::drawEditor(Display& display, uint8_t selected, int value) const {
  const uint8_t setting = menuSettingAt(selected);
  display.clear();
  display.setTextSize(1);
  display.setTextColor(TFT_YELLOW);
  display.setCursor(0, 0);
  display.print("Instellen");
  display.setTextColor(TFT_WHITE);
  display.setCursor(0, 24);
  display.print(settingLabel(setting));
  display.setTextColor(TFT_YELLOW);
  display.setCursor(0, 44);
  display.print(settingValueText(setting, value));
  display.setTextColor(TFT_WHITE);
  display.setCursor(0, 84);
  display.print("UP/DOWN: wijzig");
  display.setCursor(0, 100);
  display.print("SET: bevestig");
}

void SettingsUI::showMenu(
    Display& display, uint8_t upPin, uint8_t downPin, uint8_t setPin) {
  while (digitalRead(setPin) == LOW) {
    delay(1);
  }

  uint8_t selected = 0;
  bool editing = false;
  int editValue = 0;
  uint32_t lastButtonPress = millis();
  drawMainMenu(display, selected);

  while (millis() - lastButtonPress < 5000) {
    const uint8_t count = menuSettingCount();
    if (buttonPressed(upPin)) {
      lastButtonPress = millis();
      if (editing) {
        editValue = adjustedValue(menuSettingAt(selected), editValue, 1);
        drawEditor(display, selected, editValue);
      } else {
        selected = (selected + count - 1) % count;
        drawMainMenu(display, selected);
      }
    } else if (buttonPressed(downPin)) {
      lastButtonPress = millis();
      if (editing) {
        editValue = adjustedValue(menuSettingAt(selected), editValue, -1);
        drawEditor(display, selected, editValue);
      } else {
        selected = (selected + 1) % count;
        drawMainMenu(display, selected);
      }
    } else if (buttonPressed(setPin)) {
      lastButtonPress = millis();
      if (editing) {
        if (saveValue(menuSettingAt(selected), editValue)) {
          editing = false;
          drawMainMenu(display, selected);
        } else {
          drawEditor(display, selected, editValue);
          display.setCursor(0, 116);
          display.print("Opslaan mislukt");
        }
      } else {
        const uint8_t setting = menuSettingAt(selected);
        if (setting == defaultsSetting) {
          const bool saved = resetToDefaults();
          display.clear();
          display.setTextColor(saved ? TFT_GREEN : TFT_RED);
          display.setCursor(0, 0);
          display.print(saved ? "Defaults opgeslagen" : "Opslaan mislukt");
          if (saved) {
            selected = menuSettingCount() - 1;
          }
          delay(1000);
          drawMainMenu(display, selected);
        } else {
          editValue = settingValue(setting);
          editing = true;
          drawEditor(display, selected, editValue);
        }
      }
    }
    delay(1);
  }

  display.clear();
}
