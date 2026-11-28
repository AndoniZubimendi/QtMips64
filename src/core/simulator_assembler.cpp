// QtMips64 - port portable a Qt6 de WinMIPS64.
#include "simulator.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <istream>
#include <string>

namespace qtmips64 {

namespace {

const char* directives[] =
{
	".space",
	".asciiz",
	".align",
	".word",
	".byte",
	".ascii",
	".global",
	".data",
	".text",
	".org",
	".word32",
	".word16",
	".double",
	".code",
	nullptr
};

op_code_info codes[] = {
	{"lb",     I_TYPE, LOAD,   SI(I_LB)},
	{"lbu",    I_TYPE, LOAD,   SI(I_LBU)},
	{"sb",     I_TYPE, STORE,  SI(I_SB)},
	{"lh",     I_TYPE, LOAD,   SI(I_LH)},
	{"lhu",    I_TYPE, LOAD,   SI(I_LHU)},
	{"sh",     I_TYPE, STORE,  SI(I_SH)},
	{"lw",     I_TYPE, LOAD,   SI(I_LW)},
	{"lwu",    I_TYPE, LOAD,   SI(I_LWU)},
	{"sw",     I_TYPE, STORE,  SI(I_SW)},
	{"ld",     I_TYPE, LOAD,   SI(I_LD)},
	{"sd",     I_TYPE, STORE,  SI(I_SD)},
	{"l.d",    I_TYPE, FLOAD,  SI(I_L_D)},
	{"s.d",    I_TYPE, FSTORE, SI(I_S_D)},
	{"halt",   I_TYPE, HALT,   SI(I_HALT)},

	{"daddi",  I_TYPE, REG2I,  SI(I_DADDI)},
	{"daddui", I_TYPE, REG2I,  SI(I_DADDIU)},
	{"andi",   I_TYPE, REG2I,  SI(I_ANDI)},
	{"ori",    I_TYPE, REG2I,  SI(I_ORI)},
	{"xori",   I_TYPE, REG2I,  SI(I_XORI)},
	{"lui",    I_TYPE, REG1I,  SI(I_LUI)},

	{"slti",   I_TYPE, REG2I,  SI(I_SLTI)},
	{"sltiu",  I_TYPE, REG2I,  SI(I_SLTIU)},

	{"beq",    I_TYPE, BRANCH, SI(I_BEQ)},
	{"bne",    I_TYPE, BRANCH, SI(I_BNE)},
	{"beqz",   I_TYPE, JREGN,  SI(I_BEQZ)},
	{"bnez",   I_TYPE, JREGN,  SI(I_BNEZ)},

	{"j",      J_TYPE, JUMP,   SI(I_J)},
	{"jr",     R_TYPE, JREG,   SR(R_JR)},
	{"jal",    J_TYPE, JUMP,   SI(I_JAL)},
	{"jalr",   R_TYPE, JREG,   SR(R_JALR)},

	{"dsll",   R_TYPE, REG2S,  SR(R_DSLL)},
	{"dsrl",   R_TYPE, REG2S,  SR(R_DSRL)},
	{"dsra",   R_TYPE, REG2S,  SR(R_DSRA)},
	{"dsllv",  R_TYPE, REG3,   SR(R_DSLLV)},
	{"dsrlv",  R_TYPE, REG3,   SR(R_DSRLV)},
	{"dsrav",  R_TYPE, REG3,   SR(R_DSRAV)},
	{"movz",   R_TYPE, REG3,   SR(R_MOVZ)},
	{"movn",   R_TYPE, REG3,   SR(R_MOVN)},
	{"nop",    R_TYPE, NOP,    SR(R_NOP)},
	{"and",    R_TYPE, REG3,   SR(R_AND)},
	{"or",     R_TYPE, REG3,   SR(R_OR)},
	{"xor",    R_TYPE, REG3,   SR(R_XOR)},
	{"slt",    R_TYPE, REG3,   SR(R_SLT)},
	{"sltu",   R_TYPE, REG3,   SR(R_SLTU)},

	{"dadd",   R_TYPE, REG3,   SR(R_DADD)},
	{"daddu",  R_TYPE, REG3,   SR(R_DADDU)},
	{"dsub",   R_TYPE, REG3,   SR(R_DSUB)},
	{"dsubu",  R_TYPE, REG3,   SR(R_DSUBU)},

	{"dmul",   R_TYPE, REG3,   SR(R_DMUL)},
	{"dmulu",  R_TYPE, REG3,   SR(R_DMULU)},
	{"ddiv",   R_TYPE, REG3,   SR(R_DDIV)},
	{"ddivu",  R_TYPE, REG3,   SR(R_DDIVU)},

	{"add.d",  F_TYPE, REG3F,  SF(F_ADD_D)},
	{"sub.d",  F_TYPE, REG3F,  SF(F_SUB_D)},
	{"mul.d",  F_TYPE, REG3F,  SF(F_MUL_D)},
	{"div.d",  F_TYPE, REG3F,  SF(F_DIV_D)},
	{"mov.d",  F_TYPE, REG2F,  SF(F_MOV_D)},
	{"cvt.d.l", F_TYPE, REG2F,  SF(F_CVT_D_L)},
	{"cvt.l.d", F_TYPE, REG2F,  SF(F_CVT_L_D)},
	{"c.lt.d", F_TYPE, REG2C,  SF(F_C_LT_D)},
	{"c.le.d", F_TYPE, REG2C,  SF(F_C_LE_D)},
	{"c.eq.d", F_TYPE, REG2C,  SF(F_C_EQ_D)},

	{"bc1f",   B_TYPE, BC,     SBC1F},
	{"bc1t",   B_TYPE, BC,     SBC1T},
	{"mtc1",   M_TYPE, REGID,  SMTC1},
	{"mfc1",   M_TYPE, REGDI,  SMFC1},

	{nullptr,  0,      0,      0}
};

} // namespace

void Simulator::setParseError(int line, const std::string& detail)
{
	parseError_ = "Pasada 1 - Error en línea " + std::to_string(line);
	if (!detail.empty()) parseError_ += "\n" + detail;
}

void Simulator::setDataLine(unsigned index, const char* line)
{
	if (index < datalines.size())
		datalines[index] = line ? std::string(line) : std::string();
}

void Simulator::setCodeLine(unsigned index, const char* line)
{
	if (index < codelines.size())
		codelines[index] = line ? std::string(line) : std::string();
}


BOOL Simulator::getcodesym(const char*& ptr, WORD32* m)
{
	return getsym(code_table, static_cast<int>(code_symptr), ptr, m);
}

BOOL Simulator::getdatasym(const char*& ptr, WORD32* m)
{
	return getsym(data_table, static_cast<int>(data_symptr), ptr, m);
}

int Simulator::instruction(const char* start)
{
	int i = 0;
	char text[10];
	const char* ptr = start;

	if (ptr == nullptr) return -1;
	while (i < 10 && !delimiter(*ptr))
	{
		text[i++] = static_cast<char>(std::tolower(static_cast<unsigned char>(*ptr)));
		ptr++;
	}
	if (i > 9) return -1;
	text[i] = 0;

	for (i = 0;; i++)
	{
		if (codes[i].name == nullptr) return -1;
		if (strcmp(text, codes[i].name) == 0) break;
	}
	return i;
}

BOOL Simulator::directive(int pass, const char* ptr, const char* line)
{
	BOOL zero, bs;
	WORD32 num, m;
	WORD64 fw;
	DOUBLE64 db;
	int k, i;
	int sc, ch;
	BYTE b[10];
	char* iptr;

	if (ptr == nullptr || *ptr != '.') return FALSE;

	for (k = 0;; k++)
	{
		if (directives[k] == nullptr) return FALSE;
		if (!compare(ptr, directives[k])) continue;
		break;
	}
	while (!delimiter(*ptr)) ptr++;
	zero = TRUE;
	switch (k)
	{
	case 0:     // .space
		if (CODEORDATA == CODE) return FALSE;
		if (!getnum(ptr, &num)) return FALSE;
		if (num == 0) return FALSE;
		if (CODEORDATA == DATA)
		{
			if (pass == 2 && dataptr <= DATASIZE)
				setDataLine(dataptr / STEP, line);
			dataptr += num;
		}
		return TRUE;
	case 5:     // .ascii
		zero = FALSE;
		[[fallthrough]];
	case 1:     // .asciiz
		if (CODEORDATA == CODE) return FALSE;
		ptr = eatwhite(ptr);
		if (ptr == nullptr) return -1;
		if (*ptr != '"' && *ptr != '\'') return -1;
		sc = *ptr;
		ptr++;
		num = 0;
		iptr = const_cast<char*>(ptr);
		bs = FALSE;
		while (*iptr != sc)
		{
			if (delimiter(*iptr) == ENDLINE) return FALSE;
			if (bs)
			{
				num++;
				bs = FALSE;
			}
			else
			{
				if (*ptr == '\\') bs = TRUE;
				else num++;
			}
			iptr++;
		}
		if (zero) num++;
		if (CODEORDATA == DATA)
		{
			if (pass == 1)
			{
				dataptr += num;
				if (dataptr > DATASIZE) return FALSE;
			}
			if (pass == 2)
			{
				setDataLine(dataptr / STEP, line);
				if (zero) *iptr = 0;
				m = 0;
				bs = FALSE;
				while (m < num)
				{
					m++;
					if (bs)
					{
						if (*ptr == 'n') ch = '\n';
						else ch = *ptr;
						if (dataptr < DATASIZE)
						{
							cpu.dstat[dataptr] = WRITTEN;
							cpu.data[dataptr++] = static_cast<BYTE>(ch);
						}
						bs = FALSE;
					}
					else
					{
						if (*ptr == '\\') bs = TRUE;
						else
						{
							if (dataptr < DATASIZE)
							{
								cpu.dstat[dataptr] = WRITTEN;
								cpu.data[dataptr++] = static_cast<BYTE>(*ptr);
							}
						}
					}
					ptr++;
				}
			}
		}
		return TRUE;
	case 2:            // .align
		if (!getnum(ptr, &num)) return FALSE;
		if (num < 2 || num > 16) return FALSE;
		if (CODEORDATA == CODE) return FALSE;
		if (CODEORDATA == DATA)
		{
			dataptr = alignment(static_cast<int>(dataptr), static_cast<int>(num));
			if (pass == 2)
				setDataLine(dataptr / STEP, line);
		}
		return TRUE;
	case 3:            // .word
		if (CODEORDATA == CODE) return FALSE;
		if (pass == 1)
		{
			if (CODEORDATA == DATA)
			{
				do {
					dataptr += STEP;
				} while ((ptr = skipover(ptr, ',')) != nullptr);
				if (dataptr > DATASIZE) return FALSE;
			}
		}
		if (pass == 2)
		{
			if (!getfullnum(ptr, &fw)) return FALSE;
			if (CODEORDATA == DATA)
			{
				setDataLine(dataptr / STEP, line);
				unpack(fw, b);
				for (i = 0; i < STEP; i++)
				{
					if (dataptr >= DATASIZE) return FALSE;
					cpu.dstat[dataptr] = WRITTEN;
					cpu.data[dataptr++] = b[i];
				}
				while ((ptr = skip(ptr, ',')) != nullptr)
				{
					if (!getfullnum(ptr, &fw)) return FALSE;
					unpack(fw, b);
					for (i = 0; i < STEP; i++)
					{
						if (dataptr >= DATASIZE) return FALSE;
						cpu.dstat[dataptr] = WRITTEN;
						cpu.data[dataptr++] = b[i];
					}
				}
			}
		}
		return TRUE;

	case 10:            // .word32
		if (CODEORDATA == CODE) return FALSE;
		if (pass == 1)
		{
			if (CODEORDATA == DATA)
			{
				do {
					dataptr += 4;
				} while ((ptr = skipover(ptr, ',')) != nullptr);
				if (dataptr > DATASIZE) return FALSE;
			}
		}
		if (pass == 2)
		{
			if (!getdatasym(ptr, &num)) return FALSE;
			if (CODEORDATA == DATA)
			{
				setDataLine(dataptr / STEP, line);
				unpack32(num, b);
				for (i = 0; i < 4; i++)
				{
					if (dataptr >= DATASIZE) return FALSE;
					cpu.dstat[dataptr] = WRITTEN;
					cpu.data[dataptr++] = b[i];
				}
				while ((ptr = skip(ptr, ',')) != nullptr)
				{
					if (!getdatasym(ptr, &num)) return FALSE;
					unpack32(num, b);
					for (i = 0; i < 4; i++)
					{
						if (dataptr >= DATASIZE) return FALSE;
						cpu.dstat[dataptr] = WRITTEN;
						cpu.data[dataptr++] = b[i];
					}
				}
			}
		}
		return TRUE;
	case 11:            // .word16
		if (CODEORDATA == CODE) return FALSE;
		if (pass == 1)
		{
			if (CODEORDATA == DATA)
			{
				do {
					dataptr += 2;
				} while ((ptr = skipover(ptr, ',')) != nullptr);
				if (dataptr > DATASIZE) return FALSE;
			}
		}
		if (pass == 2)
		{
			if (!getnum(ptr, &num)) return FALSE;
			if (!in_range(num, 0xffff)) return FALSE;
			if (CODEORDATA == DATA)
			{
				setDataLine(dataptr / STEP, line);
				unpack16(static_cast<WORD16>(num), b);
				for (i = 0; i < 2; i++)
				{
					if (dataptr >= DATASIZE) return FALSE;
					cpu.dstat[dataptr] = WRITTEN;
					cpu.data[dataptr++] = b[i];
				}
				while ((ptr = skip(ptr, ',')) != nullptr)
				{
					if (!getnum(ptr, &num)) return FALSE;
					if (!in_range(num, 0xffff)) return FALSE;
					unpack16(static_cast<WORD16>(num), b);
					for (i = 0; i < 2; i++)
					{
						if (dataptr >= DATASIZE) return FALSE;
						cpu.dstat[dataptr] = WRITTEN;
						cpu.data[dataptr++] = b[i];
					}
				}
			}
		}
		return TRUE;

	case 4:            // .byte
		if (CODEORDATA == CODE) return FALSE;
		if (pass == 1)
		{
			if (CODEORDATA == DATA)
			{
				do {
					dataptr += 1;
				} while ((ptr = skipover(ptr, ',')) != nullptr);
				if (dataptr > DATASIZE) return FALSE;
			}
		}
		if (pass == 2)
		{
			if (!getnum(ptr, &num)) return FALSE;
			if (!in_range(num, 0xff)) return FALSE;
			if (CODEORDATA == DATA)
			{
				setDataLine(dataptr / STEP, line);
				if (dataptr >= DATASIZE) return FALSE;
				cpu.dstat[dataptr] = WRITTEN;
				cpu.data[dataptr++] = static_cast<unsigned char>(num);
				while ((ptr = skip(ptr, ',')) != nullptr)
				{
					if (!getnum(ptr, &num)) return FALSE;
					if (!in_range(num, 0xff)) return FALSE;
					if (dataptr >= DATASIZE) return FALSE;
					cpu.dstat[dataptr] = WRITTEN;
					cpu.data[dataptr++] = static_cast<unsigned char>(num);
				}
			}
		}
		return TRUE;
	case 6:      // .global
	case 7:      // .data
		CODEORDATA = DATA;
		if (pass == 1)
		{
			if (eatwhite(ptr) != nullptr) return FALSE;
		}
		return TRUE;
	case 12:	// double (64 bits)
		if (CODEORDATA == CODE) return FALSE;
		if (pass == 1)
		{
			if (CODEORDATA == DATA)
			{
				do {
					dataptr += STEP;
				} while ((ptr = skipover(ptr, ',')) != nullptr);
				if (dataptr > DATASIZE) return FALSE;
			}
		}
		if (pass == 2)
		{
			if (!getdouble(ptr, &db.d)) return FALSE;
			if (CODEORDATA == DATA)
			{
				setDataLine(dataptr / STEP, line);
				unpack(db.u, b);
				for (i = 0; i < STEP; i++)
				{
					if (dataptr >= DATASIZE) return FALSE;
					cpu.dstat[dataptr] = WRITTEN;
					cpu.data[dataptr++] = b[i];
				}
				while ((ptr = skip(ptr, ',')) != nullptr)
				{
					if (!getdouble(ptr, &db.d)) return FALSE;
					unpack(db.u, b);
					for (i = 0; i < STEP; i++)
					{
						if (dataptr >= DATASIZE) return FALSE;
						cpu.dstat[dataptr] = WRITTEN;
						cpu.data[dataptr++] = b[i];
					}
				}
			}
		}
		return TRUE;

	case 13:
	case 8:      // .text
		CODEORDATA = CODE;
		if (pass == 1)
		{
			if (eatwhite(ptr) != nullptr) return FALSE;
		}
		return TRUE;

	case 9:    // .org
		if (CODEORDATA == DATA)
		{
			if (!getnum(ptr, &num)) return FALSE;
			if (num < dataptr) return FALSE;
			dataptr = alignment(static_cast<int>(num), STEP);
			return TRUE;
		}
		if (CODEORDATA == CODE)
		{
			if (!getnum(ptr, &num)) return FALSE;
			if (num < codeptr || num > CODESIZE) return FALSE;
			codeptr = alignment(static_cast<int>(num), 4);
			return TRUE;
		}
		return FALSE;

	default:
		break;
	}
	return FALSE;
}

// Fill in symbol tables and check for syntax errors.
int Simulator::first_pass(const char* line, int lineptr)
{
	int len;
	const char* ptr = line;

	ptr = eatwhite(ptr);
	if (ptr == nullptr) return 0;
	if (delimiter(*ptr)) return 0;  /* blank line */

	while ((len = is_symbol(ptr)) > 0)
	{
		if (CODEORDATA == 0)
		{
			setParseError(lineptr);
			return 1;
		}
		if (CODEORDATA == CODE)
		{
			if (code_symptr >= SYMTABSIZE)
			{
				setParseError(lineptr, "La tabla de símbolos de código está llena.");
				return 1;
			}
			code_table[code_symptr].symb.assign(ptr, static_cast<size_t>(len));
			code_table[code_symptr].value = codeptr;
			ptr += len + 1; // skip over the ":"
			code_symptr++;
		}
		if (CODEORDATA == DATA)
		{
			if (data_symptr >= SYMTABSIZE)
			{
				setParseError(lineptr, "La tabla de símbolos de datos está llena.");
				return 1;
			}
			data_table[data_symptr].symb.assign(ptr, static_cast<size_t>(len));
			data_table[data_symptr].value = dataptr;
			ptr += len + 1; // skip over the ":"
			data_symptr++;
		}
		ptr = eatwhite(ptr);
		if (ptr == nullptr) return 0;
	}
	if (instruction(ptr) >= 0)
	{
		if (CODEORDATA != CODE)
		{
			setParseError(lineptr);
			return 1;
		}
		codeptr = alignment(static_cast<int>(codeptr), 4);
		codeptr += 4;
		if (codeptr > CODESIZE)
		{
			setParseError(lineptr, "No existe esa ubicación de memoria.");
			return 1;
		}
		return 0;
	}
	if (directive(1, ptr, line)) return 0;

	setParseError(lineptr);
	return 1;
}

int Simulator::second_pass(const char* line, int lineptr)
{
	WORD32 w;
	WORD32 op, code_word = 0;
	WORD32 flags = 0;
	BYTE b[4];
	int i, instruct;
	const char* start, * end, * fin;
	int rs, rt, rd, sub, type;
	BOOL error = TRUE;

	const char* ptr = line;
	ptr = eatwhite(ptr);
	if (ptr == nullptr)
		return 0;  /* blank line */

	// skip over any symbols on the line
	while (is_symbol(ptr))
	{
		while (*ptr != ':') ptr++;
		ptr++;
		ptr = eatwhite(ptr);
		if (ptr == nullptr) break;
	}

	instruct = instruction(ptr);
	if (instruct < 0)
	{ // no instruction on the line, perhaps a directive?
		if (!directive(2, ptr, line))
		{
			if (ptr != nullptr && CODEORDATA == DATA) return 1;
		}
		return 0;
	}

	// instruction found - parse it out
	start = ptr;
	op = codes[instruct].op_code;
	sub = codes[instruct].subtype;
	type = codes[instruct].type;
	while (!delimiter(*ptr)) ptr++; // advance over instruction
	fin = ptr;
	rs = rt = rd = 0;
	w = 0;
	flags = 0;

	switch (sub)
	{
	case NOP:
	case HALT:
		if (eatwhite(ptr) != nullptr) break;
		error = FALSE;
		break;

	case STORE:
	case LOAD:
		rt = getreg(ptr);
		if (rt < 0) break;
		ptr = skip(ptr, ','); if (eatwhite(ptr) == nullptr) break;
		ptr = eatwhite(ptr);
		if (*ptr == '(') w = 0;
		else if (!getdatasym(ptr, &w)) break;
		ptr = skip(ptr, '('); if (eatwhite(ptr) == nullptr) break;
		ptr = eatwhite(ptr);
		rs = getreg(ptr); if (rs < 0) break;
		ptr = skip(ptr, ')');
		if (ptr == nullptr) break;
		if (eatwhite(ptr) != nullptr) break;
		error = FALSE;
		break;
	case FSTORE:
	case FLOAD:
		rt = fgetreg(ptr); if (rt < 0) break;
		ptr = skip(ptr, ','); if (eatwhite(ptr) == nullptr) break;
		ptr = eatwhite(ptr);
		if (*ptr == '(') w = 0;
		else if (!getdatasym(ptr, &w)) break;
		ptr = skip(ptr, '('); if (eatwhite(ptr) == nullptr) break;
		ptr = eatwhite(ptr);
		rs = getreg(ptr); if (rs < 0) break;
		ptr = skip(ptr, ')');
		if (ptr == nullptr) break;
		if (eatwhite(ptr) != nullptr) break;
		error = FALSE;
		break;

	case REG2I:
		rt = getreg(ptr); if (rt < 0) break;
		ptr = skip(ptr, ','); if (eatwhite(ptr) == nullptr) break;
		ptr = eatwhite(ptr);
		rs = getreg(ptr); if (rs < 0) break;
		ptr = skip(ptr, ','); if (eatwhite(ptr) == nullptr) break;
		ptr = eatwhite(ptr);
		if (!getdatasym(ptr, &w)) break;
		if (eatwhite(ptr) != nullptr) break;
		error = FALSE;
		break;

	case REG1I:
		rt = getreg(ptr); if (rt < 0) break;
		ptr = skip(ptr, ','); if (eatwhite(ptr) == nullptr) break;
		ptr = eatwhite(ptr);
		if (!getdatasym(ptr, &w)) break;
		if (eatwhite(ptr) != nullptr) break;
		error = FALSE;
		break;

	case JREG:
		rt = getreg(ptr); if (rt < 0) break;
		if (eatwhite(ptr) != nullptr) break;
		error = FALSE;
		break;

	case REG3:
		rd = getreg(ptr); if (rd < 0) break;
		ptr = skip(ptr, ','); if (eatwhite(ptr) == nullptr) break;
		ptr = eatwhite(ptr);
		rs = getreg(ptr); if (rs < 0) break;
		ptr = skip(ptr, ','); if (eatwhite(ptr) == nullptr) break;
		ptr = eatwhite(ptr);
		rt = getreg(ptr); if (rt < 0) break;
		if (eatwhite(ptr) != nullptr) break;
		error = FALSE;
		break;

	case REG3F:
		rd = fgetreg(ptr); if (rd < 0) break;
		ptr = skip(ptr, ','); if (eatwhite(ptr) == nullptr) break;
		ptr = eatwhite(ptr);
		rs = fgetreg(ptr); if (rs < 0) break;
		ptr = skip(ptr, ','); if (eatwhite(ptr) == nullptr) break;
		ptr = eatwhite(ptr);
		rt = fgetreg(ptr); if (rt < 0) break;
		if (eatwhite(ptr) != nullptr) break;
		error = FALSE;
		break;

	case REG2F:
		rd = fgetreg(ptr); if (rd < 0) break;
		ptr = skip(ptr, ','); if (eatwhite(ptr) == nullptr) break;
		ptr = eatwhite(ptr);
		rs = fgetreg(ptr); if (rs < 0) break;
		if (eatwhite(ptr) != nullptr) break;
		error = FALSE;
		break;

	case REG2C:
		rs = fgetreg(ptr); if (rs < 0) break;
		ptr = skip(ptr, ','); if (eatwhite(ptr) == nullptr) break;
		ptr = eatwhite(ptr);
		rt = fgetreg(ptr); if (rt < 0) break;
		if (eatwhite(ptr) != nullptr) break;
		error = FALSE;
		break;

	case REGID:
	case REGDI:
		rt = getreg(ptr); if (rt < 0) break;
		ptr = skip(ptr, ','); if (eatwhite(ptr) == nullptr) break;
		ptr = eatwhite(ptr);
		rd = fgetreg(ptr); if (rd < 0) break;
		if (eatwhite(ptr) != nullptr) break;
		error = FALSE;
		break;

	case REG2S:
		rd = getreg(ptr); if (rd < 0) break;
		ptr = skip(ptr, ','); if (eatwhite(ptr) == nullptr) break;
		ptr = eatwhite(ptr);
		rs = getreg(ptr); if (rs < 0) break;
		ptr = skip(ptr, ','); if (eatwhite(ptr) == nullptr) break;
		ptr = eatwhite(ptr);
		if (!getdatasym(ptr, &flags)) break;
		if (eatwhite(ptr) != nullptr) break;
		error = FALSE;
		break;

	case JUMP:
	case BC:
		if (!getcodesym(ptr, &w)) break;
		w -= (codeptr + 4);   /* relative jump */
		w = static_cast<SIGNED32>(w) / 4;
		if (eatwhite(ptr) != nullptr) break;
		error = FALSE;
		break;

	case BRANCH:
		rt = getreg(ptr); if (rt < 0) break;
		ptr = skip(ptr, ','); if (eatwhite(ptr) == nullptr) break;
		ptr = eatwhite(ptr);
		rs = getreg(ptr); if (rs < 0) break;
		ptr = skip(ptr, ','); if (eatwhite(ptr) == nullptr) break;
		ptr = eatwhite(ptr);
		if (!getcodesym(ptr, &w)) break;
		w -= (codeptr + 4);
		w = static_cast<SIGNED32>(w) / 4;
		if (eatwhite(ptr) != nullptr) break;
		error = FALSE;
		break;

	case JREGN:
		rt = getreg(ptr); if (rt < 0) break;
		ptr = skip(ptr, ','); if (eatwhite(ptr) == nullptr) break;
		ptr = eatwhite(ptr);
		if (!getcodesym(ptr, &w)) break;
		w -= (codeptr + 4);
		w = static_cast<SIGNED32>(w) / 4;
		if (eatwhite(ptr) != nullptr) break;
		error = FALSE;
		break;

	default:
		error = FALSE;
		break;
	}

	if (!error) switch (type)
	{
	case I_TYPE:
		if (in_range(w, 0xffff))
			code_word = (op | rs << 21 | rt << 16 | (w & 0xffff));
		else error = TRUE;
		break;
	case R_TYPE:
		if (in_range(flags, 0x1F))
			code_word = (op | rs << 21 | rt << 16 | rd << 11 | flags << 6);
		else error = TRUE;
		break;
	case J_TYPE:
		if (in_range(w, 0x3ffffff)) code_word = (op | (w & 0x3ffffff));
		else error = TRUE;
		break;
	case F_TYPE:
		code_word = (op | rs << 11 | rt << 16 | rd << 6);
		break;
	case M_TYPE:
		code_word = (op | rt << 16 | rd << 11);
		break;
	case B_TYPE:
		if (in_range(w, 0xffff)) code_word = (op | (w & 0xffff));
		else error = TRUE;
		break;
	}

	codeptr = alignment(static_cast<int>(codeptr), 4);

	int ret_val = 0;
	if (error)
	{
		code_word = 0;
		if (codeptr < CODESIZE) cpu.cstat[codeptr] = 4;
		ret_val = 1;
		parseError_ = "Pasada 2 - Error en línea " + std::to_string(lineptr) +
			"\nInstrucción inválida o mal formada.";
	}

	if (ptr == nullptr)
	{
		if (codeptr / 4 < assembly.size())
		{
			assembly[codeptr / 4].clear();
			mnemonic[codeptr / 4].clear();
		}
	}
	else
	{
		end = ptr;
		int len = static_cast<int>(end - start);
		if (len > 25) len = 25;
		if (codeptr / 4 < assembly.size())
			assembly[codeptr / 4].assign(start, static_cast<size_t>(len));

		len = static_cast<int>(fin - start);
		if (len > 7) len = 7;
		std::string str1(start, static_cast<size_t>(len));
		for (char& c : str1)
			c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
		if (codeptr / 4 < mnemonic.size())
			mnemonic[codeptr / 4] = str1;
	}

	setCodeLine(codeptr / 4, line);
	unpack32(code_word, b);
	for (i = 0; i < 4; i++)
	{
		if (codeptr >= CODESIZE) break;
		cpu.code[codeptr++] = b[i];
	}

	return ret_val;
}


} // namespace qtmips64
