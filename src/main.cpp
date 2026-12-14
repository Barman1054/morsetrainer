#include "main.h"
#include "Display.h"
#include "Koch.h"
#include "MorseDecoder.h"
#include "MorseEncoder.h"
#include "SettingsUI.h"
#include "WordPicker.h"

#include <ctype.h>
#include <esp_random.h>
#include <string.h>

// ACTIE
// Maak WPM pin (3) vrij, gebruik deze niet
// Noteer dat display- MISO (GP13) niet gebruikt wordt.
const uint8_t MORSE_KEY_PIN = 2;
const uint8_t MORSE_TONE_PIN = 1;
const uint16_t MORSE_TONE_FREQUENCY_HZ = 500;
const uint8_t UP_PIN = 4;
const uint8_t DOWN_PIN = 5;
const uint8_t SET_PIN = 8;
const uint32_t MORSE_KEY_DEBOUNCE_MS = 3;
bool settingsMenuRequested = false;
Display display;
MorseDecoder morseDecoder;
MorseEncoder morseEncoder;
SettingsUI settingsUI;
WordPicker wordPicker;

bool isMorseKeyPressed() {
  static uint32_t lastChangeMs = millis();
  static bool lastRawPressed = false;
  static bool stablePressed = false;

  const bool rawPressed = digitalRead(MORSE_KEY_PIN) == LOW;
  const uint32_t now = millis();

  if (rawPressed != lastRawPressed) {
    lastRawPressed = rawPressed;
    lastChangeMs = now;
  } else if (now - lastChangeMs >= MORSE_KEY_DEBOUNCE_MS) {
    stablePressed = rawPressed;
  }

  return stablePressed;
}

bool waitForDuration(uint32_t durationMs) {
  const uint32_t start = millis();
  while (millis() - start < durationMs) {
    if (digitalRead(SET_PIN) == LOW) {
      settingsMenuRequested = true;
      return false;
    }
    delay(1);
  }
  return true;
}

void waitForVolumeSetup() {
  display.clear();
  display.setTextSize(1);
  display.setTextColor(TFT_WHITE);
  display.setCursor(0, 30);
  display.println("Zet de koptelefoon op.");
  display.println("");
  display.println("Houd de key ingedrukt");
  display.println("en stel het volume in de");
  display.println("koptelefoon in.");
  display.println("");
  display.println("Zodra je de key los laat,");
  display.println("begint de oefening");

  while (!isMorseKeyPressed()) {
    delay(1);
  }

  tone(MORSE_TONE_PIN, MORSE_TONE_FREQUENCY_HZ, 0);
  while (isMorseKeyPressed()) {
    delay(1);
  }
  noTone(MORSE_TONE_PIN);
  delay(500);
}

bool generateKochSequence(char *sequence, size_t bufferSize) {
  if (settingsUI.startlevel < 0 ||
      settingsUI.startlevel >= settingsUI.kochlevel ||
      settingsUI.kochlevel < 2 || settingsUI.kochlevel > Koch::maxLevel ||
      settingsUI.aantalKarakters < 2 ||
      settingsUI.aantalKarakters > Koch::maxChars) {
    Serial.println("Ongeldige Koch-instellingen");
    return false;
  }

  Koch generator;
  if (!generator.setLevels(static_cast<byte>(settingsUI.startlevel),
                           static_cast<byte>(settingsUI.kochlevel)) ||
      !generator.setNrOfChar(static_cast<byte>(settingsUI.aantalKarakters))) {
    Serial.println("Ongeldige Koch-instellingen");
    return false;
  }

  if (!generator.generate(sequence, bufferSize)) {
    Serial.println("Koch-reeks genereren mislukt");
    return false;
  }
  return true;
}

bool playMorseCharacter(char character, int wpm) {
  char code[7];
  if (!morseEncoder.encode(character, code, sizeof(code))) {
    Serial.print("Geen Morsecode voor karakter: ");
    Serial.println(character);
    return false;
  }

  const uint32_t unitMs = 1200UL / wpm;
  const size_t codeLength = strlen(code);
  for (size_t i = 0; i < codeLength; ++i) {
    const uint32_t toneMs = code[i] == '.' ? unitMs : 3 * unitMs;
    tone(MORSE_TONE_PIN, MORSE_TONE_FREQUENCY_HZ, toneMs);
    if (!waitForDuration(toneMs)) {
      noTone(MORSE_TONE_PIN);
      return false;
    }
    noTone(MORSE_TONE_PIN);
    if (i + 1 < codeLength && !waitForDuration(unitMs)) {
      return false;
    }
  }
  if (!waitForDuration(3 * unitMs)) {
    return false;
  }
  return true;
}

bool playMorseWord(const char* word, int wpm) {
  for (size_t i = 0; word[i] != '\0'; ++i) {
    if (!playMorseCharacter(word[i], wpm)) {
      return false;
    }
  }
  return true;
}

char waitForMorseCharacter(int wpm) {
  while (true) {
    if (digitalRead(SET_PIN) == LOW) {
      settingsMenuRequested = true;
      return '\0';
    }
    const bool keyPressed = isMorseKeyPressed();
    const char decoded = morseDecoder.update(keyPressed, wpm);
    if (decoded != '\0' && decoded != ' ') {
      return decoded;
    }
    delay(1);
  }
}

bool runMorseExercise() {
  char sequenceBuffer[Koch::maxChars + 1];
  const char* sequence = nullptr;
  int sequenceLength = 0;

  if (settingsUI.exerciseMode == 'k') {
    if (!generateKochSequence(sequenceBuffer, sizeof(sequenceBuffer))) {
      return false;
    }
    sequence = sequenceBuffer;
    sequenceLength = settingsUI.aantalKarakters;
  } else if (settingsUI.exerciseMode == 'w') {
    const char* word = wordPicker.getWord(settingsUI.wordLength);
    if (word == nullptr) {
      return false;
    }
    for (int i = 0; i < settingsUI.wordLength; ++i) {
      sequenceBuffer[i] = static_cast<char>(toupper(static_cast<unsigned char>(word[i])));
    }
    sequenceBuffer[settingsUI.wordLength] = '\0';
    sequence = sequenceBuffer;
    sequenceLength = settingsUI.wordLength;
  } else {
    Serial.println("Ongeldige oefenmodus: gebruik 'k' of 'w'");
    return false;
  }

  const bool sendWordAsWhole = settingsUI.sendWholeWord;
  bool wholeWordSent = false;
  for (int i = 0; i < sequenceLength; ++i) {
    const char expected = sequence[i];
    display.drawMorseScreen(sequence, static_cast<size_t>(i), expected, '\0');
    if (sendWordAsWhole) {
      if (!wholeWordSent) {
        if (!playMorseWord(sequence, settingsUI.morseWpm)) {
          return false;
        }
        wholeWordSent = true;
      }
    } else if (!playMorseCharacter(expected, settingsUI.morseWpm)) {
      return false;
    }

    while (true) {
      const char received = waitForMorseCharacter(settingsUI.morseWpm);
      if (received == '\0') {
        return false;
      }
      const bool correct =
          toupper(static_cast<unsigned char>(received)) ==
          toupper(static_cast<unsigned char>(expected));
      display.drawMorseScreen(sequence, static_cast<size_t>(i), expected, received, correct);
      if (correct) {
        if (!waitForDuration(300)) {
          return false;
        }
        break;
      }
      if (sendWordAsWhole) {
        if (!playMorseWord(sequence, settingsUI.morseWpm)) {
          return false;
        }
      } else if (!playMorseCharacter(expected, settingsUI.morseWpm)) {
        return false;
      }
    }
  }

  return waitForDuration(1000);
}

void setup() {
  Serial.begin(SERIAL_BAUD_RATE);
  settingsUI.load();
  pinMode(MORSE_KEY_PIN, INPUT_PULLUP);
  pinMode(MORSE_TONE_PIN, OUTPUT);
  pinMode(UP_PIN, INPUT_PULLUP);
  pinMode(DOWN_PIN, INPUT_PULLUP);
  pinMode(SET_PIN, INPUT_PULLUP);
  randomSeed(esp_random());
  Serial.println();
  Serial.println(APP_NAME " is gestart");
  display.drawSplashScreen();
  delay(2000);
  waitForVolumeSetup();
}

void loop() {
  if (settingsMenuRequested || digitalRead(SET_PIN) == LOW) {
    settingsMenuRequested = false;
    Serial.print("Morsetrainer PA1BMA v");
    Serial.println(APP_VERSION);
    settingsUI.showMenu(display, UP_PIN, DOWN_PIN, SET_PIN);
    morseDecoder = MorseDecoder();
  }

  if (!runMorseExercise()) {
    if (!settingsMenuRequested) {
      delay(1000);
    }
  }
}
