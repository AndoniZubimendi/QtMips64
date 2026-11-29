// QtMips64 - port portable a Qt6 de WinMIPS64.
#include "parser.h"

#include <cctype>
#include <cstdlib>
#include <cstring>

namespace qtmips64 {

namespace {

struct NamedRegister
{
	const char* name;
	int reg;
};

constexpr NamedRegister NamedRegisters[] = {
	{"zero", 0}, {"at", 1}, {"v0", 2}, {"v1", 3},
	{"a0", 4}, {"a1", 5}, {"a2", 6}, {"a3", 7},
	{"t0", 8}, {"t1", 9}, {"t2", 10}, {"t3", 11},
	{"t4", 12}, {"t5", 13}, {"t6", 14}, {"t7", 15},
	{"s0", 16}, {"s1", 17}, {"s2", 18}, {"s3", 19},
	{"s4", 20}, {"s5", 21}, {"s6", 22}, {"s7", 23},
	{"t8", 24}, {"t9", 25}, {"k0", 26}, {"k1", 27},
	{"gp", 28}, {"sp", 29}, {"fp", 30}, {"ra", 31},
};

bool isRegisterDelimiter(const char c)
{
	return c == '\0' || c == ' ' || c == '\t' || c == ',' ||
	       c == '(' || c == ')' || c == '#' || c == ';' ||
	       c == '\r' || c == '\n';
}

bool parseRegisterNumber(const char*& cursor, int* reg)
{
	if (!std::isdigit(static_cast<unsigned char>(*cursor))) return false;

	int value = 0;
	while (std::isdigit(static_cast<unsigned char>(*cursor)))
	{
		value = value * 10 + (*cursor - '0');
		if (value > 31) return false;
		++cursor;
	}
	*reg = value;
	return true;
}

} // namespace

const char* eatwhite(const char* ptr)
{
	if (ptr == nullptr) return nullptr;

	while (*ptr == ' ' || *ptr == 9) ptr++;
	if (*ptr == 0 || *ptr == ';' || *ptr == '#' || *ptr == '\n') return nullptr;
	return ptr;
}

int getreg(const char*& ptr)
{
	ptr = eatwhite(ptr);
	if (ptr == nullptr) return -1;

	const char* cursor = ptr;
	const char prefix =
		static_cast<char>(std::tolower(static_cast<unsigned char>(*cursor)));
	if (prefix != 'r' && prefix != '$') return -1;
	++cursor;

	int reg = -1;
	if (prefix == 'r')
	{
		if (!parseRegisterNumber(cursor, &reg)) return -1;
	}
	else if (std::isdigit(static_cast<unsigned char>(*cursor)))
	{
		if (!parseRegisterNumber(cursor, &reg)) return -1;
	}
	else
	{
		for (const NamedRegister& named : NamedRegisters)
		{
			const std::size_t length = std::strlen(named.name);
			if (std::strncmp(cursor, named.name, length) == 0)
			{
				cursor += length;
				reg = named.reg;
				break;
			}
		}
		if (reg < 0) return -1;
	}

	if (!isRegisterDelimiter(*cursor)) return -1;
	ptr = cursor;
	return reg;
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
