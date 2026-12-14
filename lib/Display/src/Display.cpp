#include "Display.h"
#include <LittleFS.h>
#include <limits.h>
#include <stdlib.h>

Display::Display()
  : tft_(),
    initialized_(false),
    filesystemReady_(false),
    receivedCharDisplayed_('\0'),
    sequenceFont_{nullptr, 0, 0, 0},
    characterFont_{nullptr, 0, 0, 0} {
}

void Display::begin() {
  if (initialized_) {
    return;
  }

  tft_.init();
  tft_.setRotation(1);
  clear();
  filesystemReady_ = LittleFS.begin(false);
  if (filesystemReady_) {
    const bool sequenceFontLoaded = loadFont("/NotoSansBold28.vlw", sequenceFont_);
    const bool characterFontLoaded = loadFont("/NotoSansBold90.vlw", characterFont_);
    if (!sequenceFontLoaded || !characterFontLoaded) {
      Serial.println("Could not load Noto Sans fonts from LittleFS");
    }
  } else {
    Serial.println("LittleFS mount failed");
  }
  initialized_ = true;
}

bool Display::readInt32(File& file, int32_t& value) {
  uint8_t bytes[4];
  if (file.read(bytes, sizeof(bytes)) != sizeof(bytes)) {
    return false;
  }

  const uint32_t unsignedValue = (static_cast<uint32_t>(bytes[0]) << 24) |
                                (static_cast<uint32_t>(bytes[1]) << 16) |
                                (static_cast<uint32_t>(bytes[2]) << 8) |
                                static_cast<uint32_t>(bytes[3]);
  value = static_cast<int32_t>(unsignedValue);
  return true;
}

bool Display::loadFont(const char* path, Font& font) {
  File file = LittleFS.open(path, "r");
  if (!file) {
    Serial.print("Font not found: ");
    Serial.println(path);
    return false;
  }

  int32_t glyphCountValue;
  int32_t version;
  int32_t pointSize;
  int32_t deprecatedMboxY;
  int32_t ascent;
  int32_t descent;
  if (!readInt32(file, glyphCountValue) || !readInt32(file, version) ||
      !readInt32(file, pointSize) || !readInt32(file, deprecatedMboxY) ||
      !readInt32(file, ascent) || !readInt32(file, descent) ||
      glyphCountValue <= 0 || glyphCountValue > 128) {
    file.close();
    return false;
  }

  Glyph* glyphs = static_cast<Glyph*>(calloc(glyphCountValue, sizeof(Glyph)));
  if (glyphs == nullptr) {
    file.close();
    return false;
  }

  uint32_t bitmapOffset = 24 + static_cast<uint32_t>(glyphCountValue) * 28;
  int16_t maxAscent = 0;
  int16_t maxDescent = 0;
  bool valid = true;

  for (int32_t i = 0; i < glyphCountValue; ++i) {
    int32_t codepoint;
    int32_t height;
    int32_t width;
    int32_t advance;
    int32_t offsetY;
    int32_t offsetX;
    int32_t padding;
    if (!readInt32(file, codepoint) || !readInt32(file, height) ||
        !readInt32(file, width) || !readInt32(file, advance) ||
        !readInt32(file, offsetY) || !readInt32(file, offsetX) ||
        !readInt32(file, padding) || codepoint < 0 || codepoint > UINT16_MAX ||
        height < 0 || height > 127 || width < 0 || width > 127 ||
        advance < 0 || advance > UINT8_MAX || offsetX < INT16_MIN ||
        offsetX > INT16_MAX || offsetY < INT16_MIN || offsetY > INT16_MAX) {
      valid = false;
      break;
    }

    glyphs[i] = {static_cast<uint16_t>(codepoint), static_cast<uint8_t>(width),
                 static_cast<uint8_t>(height), static_cast<uint8_t>(advance),
                 static_cast<int16_t>(offsetX), static_cast<int16_t>(offsetY),
                 bitmapOffset};
    const int16_t glyphAscent = static_cast<int16_t>(offsetY);
    const int16_t glyphDescent = static_cast<int16_t>(height - offsetY);
    if (glyphAscent > maxAscent) maxAscent = glyphAscent;
    if (glyphDescent > maxDescent) maxDescent = glyphDescent;
    bitmapOffset += static_cast<uint32_t>(width) * static_cast<uint32_t>(height);
  }

  valid = valid && bitmapOffset <= file.size();
  file.close();
  if (!valid) {
    free(glyphs);
    return false;
  }

  releaseFont(font);
  font.glyphs = glyphs;
  font.count = static_cast<uint16_t>(glyphCountValue);
  font.maxAscent = maxAscent;
  font.maxDescent = maxDescent;
  return true;
}

const Display::Glyph* Display::findGlyph(const Font& font, uint16_t codepoint) {
  for (uint16_t i = 0; i < font.count; ++i) {
    if (font.glyphs[i].codepoint == codepoint) {
      return &font.glyphs[i];
    }
  }
  return nullptr;
}

int16_t Display::textWidth(const Font& font, const char* text) {
  int16_t width = 0;
  while (*text != '\0') {
    const Glyph* glyph = findGlyph(font, static_cast<uint8_t>(*text++));
    if (glyph != nullptr) {
      width += glyph->advance;
    }
  }
  return width;
}

void Display::drawText(const Font& font, const char* text, int16_t x, int16_t baseline,
                       int16_t clipLeft, int16_t clipRight, uint16_t color,
                       uint16_t scaleNumerator, uint16_t scaleDenominator,
                       uint16_t scaleYNumerator, uint16_t scaleYDenominator) {
  if (!filesystemReady_ || font.glyphs == nullptr || text == nullptr) {
    return;
  }

  File file = LittleFS.open(font.glyphs == sequenceFont_.glyphs
                                ? "/NotoSansBold28.vlw"
                                : "/NotoSansBold90.vlw",
                            "r");
  if (!file) {
    return;
  }

  uint8_t row[128];
  uint16_t pixels[128];
  const uint8_t red = static_cast<uint8_t>(((color >> 11) & 0x1F) * 255 / 31);
  const uint8_t green = static_cast<uint8_t>(((color >> 5) & 0x3F) * 255 / 63);
  const uint8_t blue = static_cast<uint8_t>((color & 0x1F) * 255 / 31);
  const bool previousSwapBytes = tft_.getSwapBytes();
  tft_.setSwapBytes(true);
  tft_.startWrite();
  while (*text != '\0') {
    const Glyph* glyph = findGlyph(font, static_cast<uint8_t>(*text++));
    if (glyph == nullptr) {
      continue;
    }

    const int16_t glyphX = x + glyph->offsetX * scaleNumerator / scaleDenominator;
    const int16_t glyphY =
        baseline - glyph->offsetY * scaleYNumerator / scaleYDenominator;
    if (glyph->width > sizeof(row) || !file.seek(glyph->bitmapOffset)) {
      x += glyph->advance * scaleNumerator / scaleDenominator;
      continue;
    }

    const uint16_t scaledWidth = static_cast<uint16_t>(
        (glyph->width * scaleNumerator + scaleDenominator - 1) / scaleDenominator);
    const uint16_t scaledHeight = static_cast<uint16_t>(
        (glyph->height * scaleYNumerator + scaleYDenominator - 1) / scaleYDenominator);
    int16_t loadedSourceY = -1;
    bool rowReadFailed = false;
    for (uint16_t outputY = 0; outputY < scaledHeight; ++outputY) {
      const int16_t sourceY = static_cast<int16_t>(
          outputY * scaleYDenominator / scaleYNumerator);
      while (loadedSourceY < sourceY) {
        if (file.read(row, glyph->width) != glyph->width) {
          rowReadFailed = true;
          break;
        }
        ++loadedSourceY;
      }
      if (rowReadFailed) {
        break;
      }
      const int16_t pixelY = glyphY + static_cast<int16_t>(outputY);
      if (pixelY < 0 || pixelY >= tft_.height()) {
        continue;
      }
      uint16_t pixelCount = 0;
      int16_t runStartX = 0;
      const auto flushPixels = [&]() {
        if (pixelCount > 0) {
          tft_.pushImage(runStartX, pixelY, pixelCount, 1, pixels);
          pixelCount = 0;
        }
      };
      for (uint16_t pixelX = 0; pixelX < scaledWidth; ++pixelX) {
        const int16_t pixelScreenX = glyphX + pixelX;
        const uint8_t sourcePixelX = static_cast<uint8_t>(
            pixelX * scaleDenominator / scaleNumerator);
        const uint8_t alpha = row[sourcePixelX];
        if (alpha == 0 || pixelScreenX < clipLeft || pixelScreenX >= clipRight ||
            pixelScreenX < 0 || pixelScreenX >= tft_.width()) {
          flushPixels();
          continue;
        }
        const uint8_t blendedRed = static_cast<uint8_t>(red * alpha / 255);
        const uint8_t blendedGreen = static_cast<uint8_t>(green * alpha / 255);
        const uint8_t blendedBlue = static_cast<uint8_t>(blue * alpha / 255);
        const uint16_t blendedColor = static_cast<uint16_t>(
            ((blendedRed & 0xF8) << 8) | ((blendedGreen & 0xFC) << 3) | (blendedBlue >> 3));
        if (pixelCount == sizeof(pixels) / sizeof(pixels[0])) {
          flushPixels();
        }
        if (pixelCount == 0) {
          runStartX = pixelScreenX;
        }
        pixels[pixelCount++] = blendedColor;
      }
      flushPixels();
    }
    x += glyph->advance * scaleNumerator / scaleDenominator;
  }
  tft_.endWrite();
  tft_.setSwapBytes(previousSwapBytes);
  file.close();
}

void Display::releaseFont(Font& font) {
  free(font.glyphs);
  font = {nullptr, 0, 0, 0};
}

void Display::clear() {
  tft_.fillScreen(TFT_BLACK);
  receivedCharDisplayed_ = '\0';
}

void Display::setTextColor(uint16_t color) {
  tft_.setTextColor(color);
}

void Display::setTextSize(uint8_t size) {
  tft_.setTextSize(size);
}

void Display::setCursor(int16_t x, int16_t y) {
  tft_.setCursor(x, y);
}

void Display::print(const String& text) {
  tft_.print(text);
}

void Display::println(const String& text) {
  tft_.println(text);
}

void Display::drawHello() {
  begin();
  clear();
  setTextColor(TFT_WHITE);
  setTextSize(2);
  setCursor(20, 30);
  println("Hello");
}

void Display::drawSplashScreen() {
  begin();
  clear();
  if (sequenceFont_.glyphs == nullptr || characterFont_.glyphs == nullptr) {
    return;
  }

  const char* title = "PA1BMA";
  const char* subtitle = "morsetrainer";
  bool hasLowercaseGlyphs = true;
  for (const char* character = subtitle; *character != '\0'; ++character) {
    if (findGlyph(sequenceFont_, static_cast<uint8_t>(*character)) == nullptr) {
      hasLowercaseGlyphs = false;
      break;
    }
  }
  if (!hasLowercaseGlyphs) {
    subtitle = "MORSETRAINER";
    // Serial.println("Splash font has no lowercase glyphs; using uppercase");
  }

  const int16_t screenWidth = tft_.width();
  const int16_t titleTargetWidth = screenWidth * 56 / 100;
  const int16_t subtitleTargetWidth = screenWidth - 8;
  const int16_t titleWidth = textWidth(characterFont_, title);
  const int16_t subtitleWidth = textWidth(sequenceFont_, subtitle);
  if (titleWidth <= 0 || subtitleWidth <= 0) {
    Serial.println("Could not measure splash text");
    return;
  }

  const int16_t subtitleX = (screenWidth - subtitleTargetWidth) / 2;
  const int16_t subtitleCenter = 2 * tft_.height() / 3;
  const int16_t subtitleBaseline =
      subtitleCenter + (sequenceFont_.maxAscent - sequenceFont_.maxDescent) / 2;
  const int16_t titleHeight = characterFont_.maxAscent + characterFont_.maxDescent;
  const int16_t titleAvailableHeight =
      tft_.height() - sequenceFont_.maxAscent - sequenceFont_.maxDescent - 4;
  if (titleAvailableHeight <= 0 || titleHeight <= 0) {
    Serial.println("Not enough room for splash title");
    return;
  }

  uint16_t titleScaleNumerator = static_cast<uint16_t>(titleTargetWidth);
  uint16_t titleScaleDenominator = static_cast<uint16_t>(titleWidth);
  if (static_cast<int32_t>(titleScaleNumerator) * titleHeight >
      static_cast<int32_t>(titleAvailableHeight) * titleScaleDenominator) {
    titleScaleNumerator = static_cast<uint16_t>(titleAvailableHeight);
    titleScaleDenominator = static_cast<uint16_t>(titleHeight);
  }

  const int16_t displayedTitleWidth =
      titleWidth * titleScaleNumerator / titleScaleDenominator;
  const int16_t titleX = (screenWidth - displayedTitleWidth) / 2;
  const int16_t titleCenter = tft_.height() / 3;
  const int16_t scaledTitleAscent =
      characterFont_.maxAscent * titleScaleNumerator / titleScaleDenominator;
  const int16_t scaledTitleDescent =
      characterFont_.maxDescent * titleScaleNumerator / titleScaleDenominator;
  const int16_t titleBaseline =
      titleCenter + (scaledTitleAscent - scaledTitleDescent) / 2;
  drawText(characterFont_, title, titleX, titleBaseline, 0, screenWidth,
           TFT_YELLOW, titleScaleNumerator, titleScaleDenominator,
           titleScaleNumerator, titleScaleDenominator);
  drawText(sequenceFont_, subtitle, subtitleX, subtitleBaseline, 0, screenWidth,
           TFT_WHITE, static_cast<uint16_t>(subtitleTargetWidth),
           static_cast<uint16_t>(subtitleWidth));
}

void Display::drawMorseScreen(const char* sequence, size_t expectedIndex, char expectedChar,
                              char receivedChar, bool receivedCorrect) {
  begin();
  if (sequenceFont_.glyphs == nullptr || characterFont_.glyphs == nullptr) {
    return;
  }

  const int16_t screenWidth = tft_.width();
  const int16_t middle = screenWidth / 2;
  const int16_t characterHeight = characterFont_.maxAscent + characterFont_.maxDescent;
  const int16_t sequenceTop =
      tft_.height() - sequenceFont_.maxAscent - sequenceFont_.maxDescent;
  const int16_t availableHeight = sequenceTop > 0 ? sequenceTop - 1 : 0;
  uint16_t characterScalePercent = 120;
  if (characterHeight > 0) {
    const uint16_t maxFitPercent = static_cast<uint16_t>(
        availableHeight * 100 / characterHeight);
    if (maxFitPercent < characterScalePercent) {
      characterScalePercent = maxFitPercent;
    }
  }
  if (characterScalePercent < 100) {
    characterScalePercent = 100;
  }

  const uint16_t characterScaleXNumerator = 3 * characterScalePercent;
  const uint16_t characterScaleXDenominator = 400;
  const int16_t characterBaseline =
      characterFont_.maxAscent * characterScalePercent / 100;
  char character[2] = {0, '\0'};

  if (receivedChar == '\0') {
    clear();
  } else {
    const Glyph* previousGlyph =
        findGlyph(characterFont_, static_cast<uint8_t>(receivedCharDisplayed_));
    if (receivedCharDisplayed_ != '\0' && previousGlyph != nullptr) {
      const int16_t previousAdvance =
          previousGlyph->advance * characterScaleXNumerator / characterScaleXDenominator;
      const int16_t previousX = screenWidth - previousAdvance - 2;
      int16_t clearLeft = previousX +
                          previousGlyph->offsetX * characterScaleXNumerator /
                              characterScaleXDenominator;
      int16_t clearTop =
          characterBaseline - previousGlyph->offsetY * characterScalePercent / 100;
      int16_t clearRight = clearLeft +
                           (previousGlyph->width * characterScaleXNumerator +
                            characterScaleXDenominator - 1) /
                               characterScaleXDenominator;
      int16_t clearBottom = clearTop +
                            (previousGlyph->height * characterScalePercent + 99) / 100;
      if (clearLeft < middle) clearLeft = middle;
      if (clearTop < 0) clearTop = 0;
      if (clearRight > screenWidth) clearRight = screenWidth;
      if (clearBottom > tft_.height()) clearBottom = tft_.height();
      if (clearRight > clearLeft && clearBottom > clearTop) {
        tft_.fillRect(clearLeft, clearTop, clearRight - clearLeft,
                      clearBottom - clearTop, TFT_BLACK);
      }
    }
  }

  if (receivedChar == '\0' && expectedChar != '\0') {
    character[0] = expectedChar;
    drawText(characterFont_, character, 2, characterBaseline,
             0, middle, TFT_YELLOW, characterScaleXNumerator,
             characterScaleXDenominator, characterScalePercent, 100);
  }

  if (receivedChar != '\0') {
    character[0] = receivedChar;
    const Glyph* glyph = findGlyph(characterFont_, static_cast<uint8_t>(receivedChar));
    const int16_t advance =
        glyph == nullptr
            ? 0
            : glyph->advance * characterScaleXNumerator / characterScaleXDenominator;
    const int16_t x = glyph == nullptr ? middle : screenWidth - advance - 2;
    const uint16_t color = receivedCorrect ? TFT_GREEN : TFT_RED;
    drawText(characterFont_, character, x, characterBaseline,
             middle, screenWidth, color, characterScaleXNumerator,
             characterScaleXDenominator, characterScalePercent, 100);
    receivedCharDisplayed_ = receivedChar;
  }

  const int16_t sequenceWidth = textWidth(sequenceFont_, sequence);
  int16_t x = (screenWidth - sequenceWidth) / 2;
  const int16_t baseline = tft_.height() - sequenceFont_.maxDescent;
  for (size_t i = 0; sequence[i] != '\0'; ++i) {
    const Glyph* glyph = findGlyph(sequenceFont_, static_cast<uint8_t>(sequence[i]));
    if (glyph == nullptr) {
      continue;
    }

    character[0] = sequence[i];
    const uint16_t color = i == expectedIndex ? TFT_WHITE : TFT_BLUE;
    drawText(sequenceFont_, character, x, baseline, 0, screenWidth, color);
    x += glyph->advance;
  }
}
