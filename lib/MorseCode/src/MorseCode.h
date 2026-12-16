#pragma once

#include <stddef.h>

namespace Morse {

struct MorseCode {
  char character;
  const char *code;
};

extern const MorseCode CODES[];
extern const size_t CODE_COUNT;

}
