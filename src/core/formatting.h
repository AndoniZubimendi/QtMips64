// QtMips64 - port portable a Qt6 de WinMIPS64.
#pragma once

#include "types.h"

namespace qtmips64 {

// Legacy fixed-buffer formatters.  The caller owns the buffer and must provide
// enough space for the requested representation.
int sprintnbits(char* text, WORD32 address, int bits);
void sprintword32(char* text, WORD32 value);
void sprintdouble(char* text, double value);
void sprintword(char* text, WORD64 value);

} // namespace qtmips64
