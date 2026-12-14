#include "MorseEncoder.h"

#include <ctype.h>
#include <string.h>

namespace {
struct MorseCode {
  char character;
  const char *code;
};

const MorseCode MORSE_CODES[] = {
    {'A', ".-"},    {'B', "-..."},  {'C', "-.-."},  {'D', "-.."},
    {'E', "."},     {'F', "..-."},  {'G', "--."},   {'H', "...."},
    {'I', ".."},    {'J', ".---"},  {'K', "-.-"},   {'L', ".-.."},
    {'M', "--"},    {'N', "-."},    {'O', "---"},   {'P', ".--."},
    {'Q', "--.-"},  {'R', ".-."},   {'S', "..."},   {'T', "-"},
    {'U', "..-"},   {'V', "...-"},  {'W', ".--"},   {'X', "-..-"},
    {'Y', "-.--"},  {'Z', "--.."},  {'0', "-----"}, {'1', ".----"},
    {'2', "..---"}, {'3', "...--"}, {'4', "....-"}, {'5', "....."},
    {'6', "-...."}, {'7', "--..."}, {'8', "---.."}, {'9', "----."},
    {'.', ".-.-.-"}, {',', "--..--"}, {'?', "..--.."}, {'/', "-..-."},
    {'=', "-...-"}, {'+', ".-.-."}
};
}

bool MorseEncoder::encode(char character, char *buffer, size_t bufferSize) const {
  if (buffer == nullptr || bufferSize == 0) {
    return false;
  }
  buffer[0] = '\0';

  const char normalizedCharacter =
      static_cast<char>(toupper(static_cast<unsigned char>(character)));
  for (size_t i = 0; i < sizeof(MORSE_CODES) / sizeof(MORSE_CODES[0]); ++i) {
    if (normalizedCharacter == MORSE_CODES[i].character) {
      const size_t codeLength = strlen(MORSE_CODES[i].code);
      if (bufferSize <= codeLength) {
        return false;
      }
      memcpy(buffer, MORSE_CODES[i].code, codeLength + 1);
      return true;
    }
  }

  return false;
}
