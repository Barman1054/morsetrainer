#pragma once

#include <Arduino.h>

class MorseEncoder {
public:
  bool encode(char character, char *buffer, size_t bufferSize) const;
};
