// QtMips64 - port portable a Qt6 de WinMIPS64.
#include "packing.h"

namespace qtmips64 {

int bits(int num)
{
	int r = 0;
	while (num >>= 1) r++;
	return r;
}

SIGNED16 pack16(const BYTE* b)
{
	SIGNED16 res = static_cast<SIGNED16>(b[0]);
	res |= static_cast<SIGNED16>(b[1] << 8);
	return res;
}

void unpack16(const SIGNED16 a, BYTE* b)
{
	b[0] = static_cast<BYTE>(a);
	b[1] = static_cast<BYTE>(a >> 8);
}

WORD32 pack32(const BYTE* b)
{
	return (static_cast<WORD32>(b[3]) << 24) | (static_cast<WORD32>(b[2]) << 16) |
	       (static_cast<WORD32>(b[1]) << 8) | static_cast<WORD32>(b[0]);
}

void unpack32(const WORD32 a, BYTE* b)
{
	b[0] = static_cast<BYTE>(a);
	b[1] = static_cast<BYTE>(a >> 8);
	b[2] = static_cast<BYTE>(a >> 16);
	b[3] = static_cast<BYTE>(a >> 24);
}

WORD64 pack(const BYTE* b)
{
	WORD64 r = 0;
	for (int i = STEP - 1; i >= 0; i--)
	{
		r <<= 8;
		r |= b[i];
	}
	return r;
}

void unpack(WORD64 a, BYTE* b)
{
	for (int i = 0; i < STEP; i++)
	{
		b[i] = static_cast<BYTE>(a);
		a >>= 8;
	}
}

bool in_range(const WORD32 num, const WORD32 mask)
{
	const int n = num;
	if (n >= 0 && (num & mask) != num) return false;
	if (n < 0 && (num | mask) != 0xffffffffu) return false;
	return true;
}

} // namespace qtmips64
