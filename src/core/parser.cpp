// QtMips64 - port portable a Qt6 de WinMIPS64.
#include "parser.h"

#include <cctype>
#include <cstdlib>
#include <cstring>

namespace qtmips64 {

const char* eatwhite(const char* ptr)
{
	if (ptr == nullptr) return nullptr;

	while (*ptr == ' ' || *ptr == 9) ptr++;
	if (*ptr == 0 || *ptr == ';' || *ptr == '#' || *ptr == '\n') return nullptr;
	return ptr;
}

int getreg(const char*& ptr)
{
	int n, ch, type;
	ptr = eatwhite(ptr);
	if (ptr == nullptr) return -1;
	ch = tolower(*ptr);
	if (ch != 'r' && ch != '$') return -1;

	ptr++;
	if (ch == 'r' && !isdigit(*ptr)) return -1;

	if (strncmp(ptr, "zero", 4) == 0) { n = 0; ptr += 4; return n; }
	if (strncmp(ptr, "at", 2) == 0) { n = 1; ptr += 2; return n; }
	if (strncmp(ptr, "gp", 2) == 0) { n = 28; ptr += 2; return n; }
	if (strncmp(ptr, "sp", 2) == 0) { n = 29; ptr += 2; return n; }
	if (strncmp(ptr, "fp", 2) == 0) { n = 30; ptr += 2; return n; }
	if (strncmp(ptr, "ra", 2) == 0) { n = 31; ptr += 2; return n; }
	type = 0;
	if (strncmp(ptr, "v", 1) == 0) { type = 1; ptr++; }
	if (strncmp(ptr, "a", 1) == 0) { type = 2; ptr++; }
	if (strncmp(ptr, "t", 1) == 0) { type = 3; ptr++; }
	if (strncmp(ptr, "s", 1) == 0) { type = 4; ptr++; }
	if (strncmp(ptr, "k", 1) == 0) { type = 5; ptr++; }

	n = static_cast<int>(atoi(ptr));
	ptr++;
	while (isdigit(*ptr)) ptr++;

	switch (type)
	{
	case 1:
		if (n < 0 || n > 1) return -1;
		n += 2;
		break;
	case 2:
		if (n < 0 || n > 3) return -1;
		n += 4;
		break;
	case 3:
		if (n < 0 || n > 9) return -1;
		if (n < 8) n += 8;
		else n += 16;
		break;
	case 4:
		if (n < 0 || n > 7) return -1;
		n += 16;
		break;
	case 5:
		if (n < 0 || n > 1) return -1;
		n += 26;
		break;
	default:
		break;
	}

	while (n < 0 || n > 31) return -1;

	return n;
}

int fgetreg(const char*& ptr)
{
	ptr = eatwhite(ptr);
	if (ptr == nullptr) return -1;
	if (tolower(*ptr) != 'f') return -1;
	ptr++;
	if (!isdigit(*ptr)) return -1;
	const int n = static_cast<int>(atoi(ptr));
	ptr++;
	while (isdigit(*ptr)) ptr++;
	if (n < 0 || n > 31) return -1;
	return n;
}

int alignment(const int ptr, const int num)
{
	int r = ptr;
	const int t = r % num;
	if (t > 0) r += (num - t);
	return r;
}

WORD64 strtoint64(const char* ptr, const char** end, const int b)
{
	WORD64 n = 0;
	int ch, s = 0;
	int base = 10;

	while (*ptr == ' ' || *ptr == 9) ptr++;
	if (*ptr == '-') { s = 1; ptr++; }
	else if (*ptr == '+') ptr++;
	while (*ptr == ' ' || *ptr == 9) ptr++;

	if (b > 0) base = b;
	else
	{
		if (*ptr == '0')
		{
			ptr++;
			if (*ptr == 'x' || *ptr == 'X')
			{
				base = 16;
				ptr++;
			}
			else
				base = 8;
		}
	}
	for (;;)
	{
		ch = *ptr;
		if (base == 8)
		{
			if (ch < '0' || ch > '7') break;
			n = n * base + (ch - '0');
		}
		if (base == 10)
		{
			if (ch < '0' || ch > '9') break;
			n = n * base + (ch - '0');
		}
		if (base == 16)
		{
			if ((ch < '0' || ch > '9') && (ch < 'A' || ch > 'F') &&
			    (ch < 'a' || ch > 'f'))
				break;
			if (ch >= '0' && ch <= '9') n = n * base + (ch - '0');
			if (ch >= 'A' && ch <= 'F') n = n * base + 10 + (ch - 'A');
			if (ch >= 'a' && ch <= 'f') n = n * base + 10 + (ch - 'a');
		}
		ptr++;
	}

	if (end != nullptr) *end = ptr;
	if (s == 1) return ((~n) + 1);
	return n;
}

} // namespace qtmips64
