// QtMips64 - port portable a Qt6 de WinMIPS64.
#include "formatting.h"

#include "packing.h"

#include <cstdio>

namespace qtmips64 {

int sprintnbits(char* txt, const WORD32 addr, const int n)
{
	int nbytes = n / 8;
	if (n % 8 != 0) nbytes++;
	BYTE a[4];
	unpack32(addr, a);
	for (int i = 0; i < nbytes; i++)
		snprintf(&txt[2 * i], 3, "%02x", a[nbytes - i - 1]);
	return nbytes;
}

void sprintword32(char* txt, const WORD32 addr)
{
	snprintf(txt, 9, "%08x", static_cast<unsigned>(addr));
}

void sprintword(char* txt, WORD64 val)
{
	BYTE a[8];
	val &= MASK;
	unpack(val, a);
	for (int i = 0; i < STEP; i++)
		snprintf(&txt[2 * i], 3, "%02x", a[STEP - i - 1]);
}

void sprintdouble(char* txt, const double db)
{
	snprintf(txt, 26, "%016.8lf", db);
}

} // namespace qtmips64
