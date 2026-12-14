#ifndef KOCH_H
#define KOCH_H

#include <Arduino.h>

// Karakterset in de volgorde van Koch
static const char koch[] PROGMEM = {
    'K', 'M', 'R', 'S', 'U', 'A', 'P', 'T', 'L', 'O', 'W', 'I', '.', 'N', 'J', 'E',
    'F', '0', 'Y', 'V', ',', 'G', '5', '/', 'Q', '9', 'Z', 'H', '3', '8', 'B', '?',
    '4', '2', '7', 'C', '1', 'D', '6', 'X', '\0'
};

class Koch {
public:
    static const byte maxChars = 8;
    static const byte maxLevel = sizeof(koch) - 2;

    Koch(byte startLevel = 0, byte kochLevel = 2, byte nrOfChar = 2);

    bool setLevels(byte startLevel, byte kochLevel);
    bool setNrOfChar(byte nrOfChar);
    bool generate(char* buffer, size_t bufferSize);
    String generate();

private:
    static const byte charCount = sizeof(koch) - 1;

    byte kochLevel_;
    byte startLevel_;
    byte nrOfChar_;
};

#endif