#pragma once

#include <Arduino.h>
#include <FS.h>
#include <TFT_eSPI.h>

class Display {
public:
  Display();

  void begin();
  void clear();
  void setTextColor(uint16_t color);
  void setTextSize(uint8_t size);
  void setCursor(int16_t x, int16_t y);
  void print(const String& text);
  void println(const String& text);
  void drawHello();
  void drawSplashScreen();
  void drawMorseScreen(const char* sequence, size_t expectedIndex, char expectedChar,
                       char receivedChar, bool receivedCorrect = true);

private:
  struct Glyph {
    uint16_t codepoint;
    uint8_t width;
    uint8_t height;
    uint8_t advance;
    int16_t offsetX;
    int16_t offsetY;
    uint32_t bitmapOffset;
  };

  struct Font {
    Glyph* glyphs;
    uint16_t count;
    int16_t maxAscent;
    int16_t maxDescent;
  };

  bool loadFont(const char* path, Font& font);
  static bool readInt32(File& file, int32_t& value);
  static const Glyph* findGlyph(const Font& font, uint16_t codepoint);
  static int16_t textWidth(const Font& font, const char* text);
  void drawText(const Font& font, const char* text, int16_t x, int16_t baseline,
                int16_t clipLeft, int16_t clipRight, uint16_t color,
                uint16_t scaleNumerator = 1, uint16_t scaleDenominator = 1,
                uint16_t scaleYNumerator = 1, uint16_t scaleYDenominator = 1);
  void releaseFont(Font& font);

  TFT_eSPI tft_;
  bool initialized_;
  bool filesystemReady_;
  char receivedCharDisplayed_;
  Font sequenceFont_;
  Font characterFont_;
};
