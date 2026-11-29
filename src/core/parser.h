// QtMips64 - port portable a Qt6 de WinMIPS64.
#pragma once

#include "types.h"

namespace qtmips64 {

const char* eatwhite(const char* ptr);
int getreg(const char*& ptr);
int fgetreg(const char*& ptr);

// Aligns ptr up to the next num-byte boundary.
int alignment(int ptr, int num);

WORD64 strtoint64(const char* ptr, const char** end, int base);

} // namespace qtmips64
