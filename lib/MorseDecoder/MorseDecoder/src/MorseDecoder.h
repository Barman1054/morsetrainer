#pragma once

#include <Arduino.h>

class MorseDecoder {
public:
  MorseDecoder();
  char update(bool keyPressed, int wpm);

private:
  void appendMark(char mark);
  char decodeSequence() const;
  char processGap(uint32_t now, uint32_t unitMs);

  char sequence_[8];
  uint8_t length_;
  bool sequenceOverflow_;
  bool keyDown_;
  bool hasSignal_;
  bool characterPrinted_;
  bool wordSpacePrinted_;
  uint32_t keyDownAt_;
  uint32_t lastKeyUpAt_;
};
