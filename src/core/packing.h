// QtMips64 - port portable a Qt6 de WinMIPS64.
#pragma once

#include "types.h"

namespace qtmips64 {

// Minimum number of bits needed to represent a value.
int bits(int num);

// Checks that num fits in the number of bits set in mask.
bool in_range(WORD32 num, WORD32 mask);

SIGNED16 pack16(const BYTE* bytes);
void unpack16(SIGNED16 value, BYTE* bytes);

WORD32 pack32(const BYTE* bytes);
void unpack32(WORD32 value, BYTE* bytes);

WORD64 pack(const BYTE* bytes);
void unpack(WORD64 value, BYTE* bytes);

} // namespace qtmips64
