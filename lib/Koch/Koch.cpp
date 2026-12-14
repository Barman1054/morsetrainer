#include "Koch.h"

Koch::Koch(byte startLevel, byte kochLevel, byte nrOfChar)
	: kochLevel_(2), startLevel_(0), nrOfChar_(2) {
	setLevels(startLevel, kochLevel);
	setNrOfChar(nrOfChar);
}

bool Koch::setLevels(byte startLevel, byte kochLevel) {
	if (startLevel >= kochLevel || kochLevel >= charCount) {
		return false;
	}

	startLevel_ = startLevel;
	kochLevel_ = kochLevel;
	return true;
}

bool Koch::setNrOfChar(byte nrOfChar) {
	if (nrOfChar == 0 || nrOfChar > maxChars) {
		return false;
	}

	nrOfChar_ = nrOfChar;
	return true;
}

bool Koch::generate(char* buffer, size_t bufferSize) {
	if (buffer == nullptr || bufferSize <= nrOfChar_) {
		if (buffer != nullptr && bufferSize > 0) {
			buffer[0] = '\0';
		}
		return false;
	}

	for (byte i = 0; i < nrOfChar_; ++i) {
		const byte index = random(startLevel_, kochLevel_ + 1);
		buffer[i] = static_cast<char>(pgm_read_byte(&koch[index]));
	}
	buffer[nrOfChar_] = '\0';

	return true;
}

String Koch::generate() {
	char buffer[maxChars + 1];
	if (!generate(buffer, sizeof(buffer))) {
		return String();
	}
	return String(buffer);
}
