// Adapted from WinMIPS64's original utils.cpp for the QtMips64 port.
// The algorithm is the original one; only the platform types/formatting changed.

#include "types.h"
#include <array>
#include <string_view>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include "utils.h"

namespace qtmips64 {

/* Architectural globals */

int bits(int num)
{
	int r = 0;
	while (num >>= 1) r++;
	return r;
}

// print out nbits, rounded up to nearest byte


// TODO: should pass txt size
int sprintnbits(char* txt, const WORD32 addr, const int n)
{
	int i, nbytes = n / 8;
	if (n % 8 != 0) nbytes++;
	BYTE a[4];
	unpack32(addr, a);
	for (i = 0; i < nbytes; i++) snprintf(&txt[2 * i], 3, "%02x", a[nbytes - i - 1]);
	return nbytes;
}


SIGNED16 pack16(const BYTE* b)
{ /* pack bytes into 16-bit half-word */
	SIGNED16 res = static_cast<SIGNED16>(b[0]);
	res |= static_cast<SIGNED16>(b[1] << 8);
	return res;
}

void unpack16(const SIGNED16 a, BYTE* b)
{ /* unpack bytes from a half-word */
	b[0] = static_cast<BYTE>(a);
	b[1] = static_cast<BYTE>(a >> 8);
}

WORD32 pack32(const BYTE* b)
{ /* pack bytes into a 32-bit Word */
	return (static_cast<WORD32>(b[3]) << 24) | (static_cast<WORD32>(b[2]) << 16) | (static_cast<WORD32>(b[1]) << 8) | static_cast<WORD32>(b[0]);
}

void unpack32(const WORD32 a, BYTE* b)
{ /* unpack bytes from a word */
	b[0] = static_cast<BYTE>(a);
	b[1] = static_cast<BYTE>(a >> 8);
	b[2] = static_cast<BYTE>(a >> 16);
	b[3] = static_cast<BYTE>(a >> 24);
}

WORD64 pack(const BYTE* b)
{
	int i;
	WORD64 r = 0;
	for (i = STEP - 1; i >= 0; i--)
	{
		r <<= 8;
		r |= b[i];
	}
	return r;
}

void unpack(WORD64 a, BYTE* b)
{
	int i;
	for (i = 0; i < STEP; i++)
	{
		b[i] = static_cast<BYTE>(a);
		a >>= 8;
	}
}

// TODO: should pass txt size
void sprintword32(char* txt, const WORD32 addr)
{
	snprintf(txt, 9, "%08x", static_cast<unsigned>(addr));
}


// TODO: should pass txt size
void sprintword(char* txt, WORD64 val)
{
	int i;
	BYTE a[8];
	val &= MASK;
	unpack(val, a);
	for (i = 0; i < STEP; i++) snprintf(&txt[2 * i], 3, "%02x", a[STEP - i - 1]);
}

void sprintdouble(char* txt, const double db)
{
	snprintf(txt, 26, "%016.8lf", db);
}

bool in_range(const WORD32 num, const WORD32 mask)
{ // check that num will fit into the number of bits in mask
	const int n = num;
	if (n >= 0 && (num & mask) != num) return false;
	if (n < 0 && (num | mask) != 0xffffffffu)  return false;
	return true;
}

/* align objects on num-byte boundaries */

int alignment(const int ptr, const int num)
{
	int t, r = ptr;
	t = r % num;
	if (t > 0) r += (num - t);
	return r;
}

int delimiter(const int c)
{
	if (c == ';' || c == '#') return COMMENT;
	if (c == 0 || c == '\n') return ENDLINE;
	if (c == ' ' || c == 9)  return SPACE;
	return 0;
}

int compare(const std::string_view s1, const std::string_view s2)
{ // compare strings, up to 0 in the second with all of the first
	const char* ptr1 = s1.data();
	const char* ptr2 = s2.data();
	int incr = 0;
	if (ptr1 == nullptr) return 0;
	while (*ptr2 == *ptr1)
	{
		if (*ptr2 == 0) break;
		ptr1++; ptr2++; incr++;
	}
	if (*ptr2 == 0 && !isalnum(static_cast<unsigned char>(*ptr1))) return incr;
	return 0;

}

const char* skipover(const char* ptr, const char c)
{ // skip over anything to get to c

	int res;
	while (*ptr != c)
	{
		res = delimiter(*ptr);
		if (res == ENDLINE || res == COMMENT) return nullptr;
		if (c == ',' && *ptr == '(') return nullptr;
		ptr++;
	}
	ptr++;

	return ptr;
}

const char* skip(const char* ptr, const char c)
{ // skip over next c

	ptr = eatwhite(ptr);
	if (ptr == nullptr) return nullptr;
	if (*ptr != c) return nullptr;
	ptr++;
	return ptr;

	/*
		int res;
		while (*ptr!=c)
		{
			res=delimiter(*ptr);
			if (res==ENDLINE || res==COMMENT) return nullptr;
			if (c==',' && *ptr=='(') return nullptr;
			ptr++;
		}
		ptr++;

		return ptr;
	*/
}

int is_symbol(const char* start)
{
	int len = 0;
	const char* ptr = start;
	while (!delimiter(*ptr)) { ptr++; len++; }
	ptr--; len--;
	if (*ptr == ':') return len;
	return 0;
}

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
	if (ptr == nullptr) return (-1);
	ch = tolower(*ptr);
	if (ch != 'r' && ch != '$') return (-1);

	ptr++;
	if (ch == 'r' && !isdigit(*ptr)) return (-1);

	/* check for register pseudo-name */
	type = 0;
	if (strncmp(ptr, "zero", 4) == 0) { n = 0; ptr += 4; return n; }
	if (strncmp(ptr, "at", 2) == 0) { n = 1; ptr += 2; return n; }
	if (strncmp(ptr, "gp", 2) == 0) { n = 28; ptr += 2; return n; }
	if (strncmp(ptr, "sp", 2) == 0) { n = 29; ptr += 2; return n; }
	if (strncmp(ptr, "fp", 2) == 0) { n = 30; ptr += 2; return n; }
	if (strncmp(ptr, "ra", 2) == 0) { n = 31; ptr += 2; return n; }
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
		if (n < 0 || n>1) return -1;
		n += 2;
		break;
	case 2:
		if (n < 0 || n>3) return -1;
		n += 4;
		break;
	case 3:
		if (n < 0 || n>9) return -1;
		if (n < 8) n += 8;
		else n += 16;
		break;
	case 4:
		if (n < 0 || n>7) return -1;
		n += 16;
		break;
	case 5:
		if (n < 0 || n>1) return -1;
		n += 26;
		break;

	default: break;
	}

	while (n < 0 || n>31) return (-1);

	return n;
}

int fgetreg(const char*& ptr)
{
	int n;
	ptr = eatwhite(ptr);
	if (ptr == nullptr) return (-1);
	if (tolower(*ptr) != 'f') return (-1);
	ptr++;
	if (!isdigit(*ptr)) return (-1);
	n = static_cast<int>(atoi(ptr));
	ptr++;
	while (isdigit(*ptr)) ptr++;
	if (n < 0 || n>31) return (-1);
	return n;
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
			if (ch < '0' || ch>'7') break;
			n = n * base + (ch - '0');
		}
		if (base == 10)
		{
			if (ch < '0' || ch>'9') break;
			n = n * base + (ch - '0');
		}
		if (base == 16)
		{
			if ((ch < '0' || ch>'9') && (ch < 'A' || ch>'F') && (ch < 'a' || ch>'f'))
				break;
			if (ch >= '0' && ch <= '9') n = n * base + (ch - '0');
			if (ch >= 'A' && ch <= 'F') n = n * base + 10 + (ch - 'A');
			if (ch >= 'a' && ch <= 'f') n = n * base + 10 + (ch - 'a');
		}
		ptr++;
	}

	if (end != nullptr)	*end = ptr;

	if (s == 1) return ((~n) + 1);

	return n;
}

bool getfullnum(const char*& ptr, WORD64* num)
{
	WORD64 m;
	*num = 0;
	ptr = eatwhite(ptr);
	if (ptr == nullptr) return false;
	//   if (*ptr=='#') ptr++;   // skip over #
	if (!isdigit(*ptr) && *ptr != '-' && *ptr != '+') return false;

	m = strtoint64(ptr, &ptr, 0);

	*num = m;

	return true;
}

bool getdouble(const char*& ptr, double* num)
{
	double m;
	ptr = eatwhite(ptr);
	if (ptr == nullptr) return false;
	//  if (*ptr=='#') ptr++;   /* skip over # */
	if (!isdigit(*ptr) && *ptr != '.' && *ptr != '-' && *ptr != '+') return false;

	m = strtod(ptr, const_cast<char**>(&ptr));

	*num = m;

	return true;
}

bool getnum(const char*& ptr, WORD32* n)
{
	int sign = 1;
	ptr = eatwhite(ptr);
	if (ptr == nullptr) return false;
	//    if (*ptr=='#') ptr++;   // skip over #
	if (!isdigit(*ptr) && *ptr != '-' && *ptr != '+') return false;

	if (*ptr == '-') { sign = -1; ptr++; }
	if (*ptr == '+') ptr++;

	*n = static_cast<int>(strtoul(ptr, const_cast<char**>(&ptr), 0));

	*n *= sign;

	return true;
}

/*
   get symbol from a symbol table
   This should use a hash table....
*/

bool getsym(const symbol_table* table, const int size, const char*& ptr, WORD32* n)
{
	int k, incr;
	WORD32 m;
	const char* sptr;
	ptr = eatwhite(ptr);
	if (ptr == nullptr) return false;
	if (getnum(ptr, &m))
	{ // its a number!
		*n = m;
		return true;
	}

	for (k = 0; k < size; k++)
	{
		sptr = table[k].symb.c_str();
		incr = compare(ptr, sptr);

		if (incr)
		{
			*n = table[k].value;
			// check for + or - an integer
			ptr += incr;
			if (eatwhite(ptr) == nullptr) return true; // nothing else on the line
			ptr = eatwhite(ptr);                    // move up to wahtever it is...
			if (*ptr == '-' || *ptr == '+')
			{
				if (getnum(ptr, &m)) *n += m;
			}
			return true;
		}
	}
	return false;
}

void init_processor(processor* cpu, const int codesize, const int datasize)
{
	for (std::size_t i = 0; i < cpu->rreg.size(); i++)
	{
		cpu->rreg[i].val = cpu->wreg[i].val = 0;
		cpu->rreg[i].source = cpu->wreg[i].source = FROM_REGISTER;
	}
	cpu->PC = 0;
	cpu->codesize = codesize;
	cpu->datasize = datasize;
	cpu->code = {};
	cpu->cstat = {};
	cpu->data = {};
	cpu->dstat = {};
	cpu->status = RUNNING;
}

void init_pipeline(pipeline* pipe, const int ADDS, const int MULS, const int DIVS)
{
	int i;
	pipe->branch = false;
	pipe->destination = 0;
	pipe->ADD_LATENCY = ADDS;
	pipe->MUL_LATENCY = MULS;
	pipe->DIV_LATENCY = DIVS;

	pipe->if_id.active = false;
	pipe->integer.active = false;
	pipe->ex_mem.active = false;
	pipe->mem_wb.active = false;
	for (i = 0; i < ADDS; i++) pipe->a[i].active = false;
	for (i = 0; i < MULS; i++) pipe->m[i].active = false;
	pipe->div.active = false;
	pipe->div.cycles = 0;
	pipe->active = true;
	pipe->halting = false;
	pipe->mem_wb.condition = true;
	pipe->ex_mem.condition = true;
}

static std::array<char const*, 32> conventionRegisterName = {
  "0 ",
  "at",
  "v0",
  "v1",
  "a0",
  "a1",
  "a2",
  "a3",
  "t0",
  "t1",
  "t2",
  "t3",
  "t4",
  "t5",
  "t6",
  "t7",
  "s0",
  "s1",
  "s2",
  "s3",
  "s4",
  "s5",
  "s6",
  "s7",
  "t8",
  "t9",
  "k0",
  "k1",
  "gp",
  "sp",
  "fp",
  "ra"
};

char* registerName(const int regnum, char* buffer, const bool registerAsNumber) {
	// TODO buffer size 10 is fixed, should be passed as parameter
	if (registerAsNumber == true) {
		snprintf(buffer, 10, "R%d=  ", regnum);
	}
	else {
		snprintf(buffer, 10, "$%s=  ", conventionRegisterName[regnum]);
	}

	return buffer;
}

} // namespace qtmips64
