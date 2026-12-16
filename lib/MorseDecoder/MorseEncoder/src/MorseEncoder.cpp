#include "MorseEncoder.h"
#include "MorseCode.h"

#include <ctype.h>
#include <string.h>

bool MorseEncoder::encode(char character, char *buffer, size_t bufferSize) const {
  if (buffer == nullptr || bufferSize == 0) {
    return false;
  }
  buffer[0] = '\0';

  const char normalizedCharacter =
      static_cast<char>(toupper(static_cast<unsigned char>(character)));
  for (size_t i = 0; i < Morse::CODE_COUNT; ++i) {
    if (normalizedCharacter == Morse::CODES[i].character) {
      const size_t codeLength = strlen(Morse::CODES[i].code);
      if (bufferSize <= codeLength) {
        return false;
      }
      memcpy(buffer, Morse::CODES[i].code, codeLength + 1);
      return true;
    }
  }

  return false;
}
