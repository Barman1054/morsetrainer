#include "MorseDecoder.h"

#include <string.h>

namespace {
struct MorseCode {
  const char *code;
  char character;
};

const MorseCode MORSE_CODES[] = {
    {".-", 'A'},    {"-...", 'B'},  {"-.-.", 'C'},  {"-..", 'D'},
    {".", 'E'},     {"..-.", 'F'},  {"--.", 'G'},   {"....", 'H'},
    {"..", 'I'},    {".---", 'J'},  {"-.-", 'K'},   {".-..", 'L'},
    {"--", 'M'},    {"-.", 'N'},    {"---", 'O'},   {".--.", 'P'},
    {"--.-", 'Q'},  {".-.", 'R'},   {"...", 'S'},   {"-", 'T'},
    {"..-", 'U'},   {"...-", 'V'},  {".--", 'W'},   {"-..-", 'X'},
    {"-.--", 'Y'},  {"--..", 'Z'},  {"-----", '0'}, {".----", '1'},
    {"..---", '2'}, {"...--", '3'}, {"....-", '4'}, {".....", '5'},
    {"-....", '6'}, {"--...", '7'}, {"---..", '8'}, {"----.", '9'},
    {".-.-.-", '.'}, {"--..--", ','}, {"..--..", '?'}, {"-..-.", '/'},
    {"-...-", '='}, {".-.-.", '+'}
};
}

MorseDecoder::MorseDecoder()
    : sequence_{'\0'},
      length_(0),
      sequenceOverflow_(false),
      keyDown_(false),
      hasSignal_(false),
      characterPrinted_(false),
      wordSpacePrinted_(false),
      keyDownAt_(0),
      lastKeyUpAt_(0) {
}

void MorseDecoder::appendMark(char mark) {
  if (length_ < sizeof(sequence_) - 1) {
    sequence_[length_++] = mark;
    sequence_[length_] = '\0';
  } else {
    sequenceOverflow_ = true;
  }
}

char MorseDecoder::decodeSequence() const {
  if (sequenceOverflow_) {
    return '?';
  }

  for (size_t i = 0; i < sizeof(MORSE_CODES) / sizeof(MORSE_CODES[0]); ++i) {
    if (strcmp(sequence_, MORSE_CODES[i].code) == 0) {
      return MORSE_CODES[i].character;
    }
  }
  return '?';
}

char MorseDecoder::processGap(uint32_t now, uint32_t unitMs) {
  if (!hasSignal_) {
    return '\0';
  }

  const uint32_t gap = now - lastKeyUpAt_;
  if (!characterPrinted_ && gap >= 3 * unitMs) {
    const char decoded = decodeSequence();
    length_ = 0;
    sequence_[0] = '\0';
    sequenceOverflow_ = false;
    characterPrinted_ = true;
    return decoded;
  }

  if (characterPrinted_ && !wordSpacePrinted_ && gap >= 7 * unitMs) {
    wordSpacePrinted_ = true;
    return ' ';
  }

  return '\0';
}

char MorseDecoder::update(bool keyPressed, int wpm) {
  if (wpm < 5) {
    wpm = 5;
  } else if (wpm > 15) {
    wpm = 15;
  }

  const uint32_t unitMs = 1200UL / wpm;
  const uint32_t now = millis();
  char output = '\0';

  if (!keyDown_) {
    output = processGap(now, unitMs);
  }

  if (keyPressed && !keyDown_) {
    keyDown_ = true;
    keyDownAt_ = now;
    hasSignal_ = false;
    characterPrinted_ = false;
    wordSpacePrinted_ = false;
  } else if (!keyPressed && keyDown_) {
    const uint32_t pressDuration = now - keyDownAt_;
    appendMark(pressDuration < 2 * unitMs ? '.' : '-');
    lastKeyUpAt_ = now;
    keyDown_ = false;
    hasSignal_ = true;
    characterPrinted_ = false;
    wordSpacePrinted_ = false;
  }

  return output;
}
