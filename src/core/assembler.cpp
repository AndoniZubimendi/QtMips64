// QtMips64 - port portable a Qt6 de WinMIPS64.
#include "assembler.h"
#include "packing.h"
#include "parser.h"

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
	{"lb",     I_TYPE, InstructionType::Load,   SI(I_LB)},
	{"lbu",    I_TYPE, InstructionType::Load,   SI(I_LBU)},
	{"sb",     I_TYPE, InstructionType::Store,  SI(I_SB)},
	{"lh",     I_TYPE, InstructionType::Load,   SI(I_LH)},
	{"lhu",    I_TYPE, InstructionType::Load,   SI(I_LHU)},
	{"sh",     I_TYPE, InstructionType::Store,  SI(I_SH)},
	{"lw",     I_TYPE, InstructionType::Load,   SI(I_LW)},
	{"lwu",    I_TYPE, InstructionType::Load,   SI(I_LWU)},
	{"sw",     I_TYPE, InstructionType::Store,  SI(I_SW)},
	{"ld",     I_TYPE, InstructionType::Load,   SI(I_LD)},
	{"sd",     I_TYPE, InstructionType::Store,  SI(I_SD)},
	{"l.d",    I_TYPE, InstructionType::FLoad,  SI(I_L_D)},
	{"s.d",    I_TYPE, InstructionType::FStore, SI(I_S_D)},
	{"halt",   I_TYPE, InstructionType::Halt,   SI(I_HALT)},

	{"daddi",  I_TYPE, InstructionType::Reg2I,  SI(I_DADDI)},
	{"daddui", I_TYPE, InstructionType::Reg2I,  SI(I_DADDIU)},
	{"andi",   I_TYPE, InstructionType::Reg2I,  SI(I_ANDI)},
	{"ori",    I_TYPE, InstructionType::Reg2I,  SI(I_ORI)},
	{"xori",   I_TYPE, InstructionType::Reg2I,  SI(I_XORI)},
	{"lui",    I_TYPE, InstructionType::Reg1I,  SI(I_LUI)},

	{"slti",   I_TYPE, InstructionType::Reg2I,  SI(I_SLTI)},
	{"sltiu",  I_TYPE, InstructionType::Reg2I,  SI(I_SLTIU)},

	{"beq",    I_TYPE, InstructionType::Branch, SI(I_BEQ)},
	{"bne",    I_TYPE, InstructionType::Branch, SI(I_BNE)},
	{"beqz",   I_TYPE, InstructionType::JRegN,  SI(I_BEQZ)},
	{"bnez",   I_TYPE, InstructionType::JRegN,  SI(I_BNEZ)},

	{"j",      J_TYPE, InstructionType::Jump,   SI(I_J)},
	{"jr",     R_TYPE, InstructionType::JReg,   SR(R_JR)},
	{"jal",    J_TYPE, InstructionType::Jump,   SI(I_JAL)},
	{"jalr",   R_TYPE, InstructionType::JReg,   SR(R_JALR)},

	{"dsll",   R_TYPE, InstructionType::Reg2S,  SR(R_DSLL)},
	{"dsrl",   R_TYPE, InstructionType::Reg2S,  SR(R_DSRL)},
	{"dsra",   R_TYPE, InstructionType::Reg2S,  SR(R_DSRA)},
	{"dsllv",  R_TYPE, InstructionType::Reg3,   SR(R_DSLLV)},
	{"dsrlv",  R_TYPE, InstructionType::Reg3,   SR(R_DSRLV)},
	{"dsrav",  R_TYPE, InstructionType::Reg3,   SR(R_DSRAV)},
	{"movz",   R_TYPE, InstructionType::Reg3,   SR(R_MOVZ)},
	{"movn",   R_TYPE, InstructionType::Reg3,   SR(R_MOVN)},
	{"nop",    R_TYPE, InstructionType::Nop,    SR(R_NOP)},
	{"and",    R_TYPE, InstructionType::Reg3,   SR(R_AND)},
	{"or",     R_TYPE, InstructionType::Reg3,   SR(R_OR)},
	{"xor",    R_TYPE, InstructionType::Reg3,   SR(R_XOR)},
	{"slt",    R_TYPE, InstructionType::Reg3,   SR(R_SLT)},
	{"sltu",   R_TYPE, InstructionType::Reg3,   SR(R_SLTU)},

	{"dadd",   R_TYPE, InstructionType::Reg3,   SR(R_DADD)},
	{"daddu",  R_TYPE, InstructionType::Reg3,   SR(R_DADDU)},
	{"dsub",   R_TYPE, InstructionType::Reg3,   SR(R_DSUB)},
	{"dsubu",  R_TYPE, InstructionType::Reg3,   SR(R_DSUBU)},

	{"dmul",   R_TYPE, InstructionType::Reg3,   SR(R_DMUL)},
	{"dmulu",  R_TYPE, InstructionType::Reg3,   SR(R_DMULU)},
	{"ddiv",   R_TYPE, InstructionType::Reg3,   SR(R_DDIV)},
	{"ddivu",  R_TYPE, InstructionType::Reg3,   SR(R_DDIVU)},

	{"add.d",  F_TYPE, InstructionType::Reg3F,  SF(F_ADD_D)},
	{"sub.d",  F_TYPE, InstructionType::Reg3F,  SF(F_SUB_D)},
	{"mul.d",  F_TYPE, InstructionType::Reg3F,  SF(F_MUL_D)},
	{"div.d",  F_TYPE, InstructionType::Reg3F,  SF(F_DIV_D)},
	{"mov.d",  F_TYPE, InstructionType::Reg2F,  SF(F_MOV_D)},
	{"cvt.d.l", F_TYPE, InstructionType::Reg2F,  SF(F_CVT_D_L)},
	{"cvt.l.d", F_TYPE, InstructionType::Reg2F,  SF(F_CVT_L_D)},
	{"c.lt.d", F_TYPE, InstructionType::Reg2C,  SF(F_C_LT_D)},
	{"c.le.d", F_TYPE, InstructionType::Reg2C,  SF(F_C_LE_D)},
	{"c.eq.d", F_TYPE, InstructionType::Reg2C,  SF(F_C_EQ_D)},

	{"bc1f",   B_TYPE, InstructionType::Bc,     SBC1F},
	{"bc1t",   B_TYPE, InstructionType::Bc,     SBC1T},
	{"mtc1",   M_TYPE, InstructionType::RegId,  SMTC1},
	{"mfc1",   M_TYPE, InstructionType::RegDI,  SMFC1},

	{nullptr,  0,      InstructionType::Nop, 0}
};

} // namespace


Assembler::Assembler(Memory& memory, const unsigned codeSize, const unsigned dataSize)
	: memory_(memory), codeSize_(codeSize), dataSize_(dataSize)
{
	resize(codeSize_, dataSize_);
}

void Assembler::resize(const unsigned codeSize, const unsigned dataSize)
{
	codeSize_ = codeSize;
	dataSize_ = dataSize;
	codelines_.assign(codeSize_ / 4, std::string());
	assembly_.assign(codeSize_ / 4, std::string());
	mnemonic_.assign(codeSize_ / 4, std::string());
	codeLineNumbers_.assign(codeSize_ / 4, 0);
	datalines_.assign(dataSize_ / STEP, std::string());
}

void Assembler::reset()
{
	codeptr_ = dataptr_ = codeSymptr_ = dataSymptr_ = 0;
	codeOrData_ = 0;
	parseError_.clear();
	for (auto& line : codelines_) line.clear();
	for (auto& line : assembly_) line.clear();
	for (auto& line : mnemonic_) line.clear();
	for (auto& n : codeLineNumbers_) n = 0;
	for (auto& line : datalines_) line.clear();
	std::ranges::fill(codeTable_, symbol_table{});
	std::ranges::fill(dataTable_, symbol_table{});
}

void Assembler::clearDatalines()
{
	for (auto& line : datalines_) line.clear();
}

// This function reads a line even if not terminated by CR/LF.
int Assembler::mygets(char* line, const int max, std::istream& fp)
{
	int i = 0;
	char ch = 0;

	do
	{
		if (!fp.get(ch))
		{
			if (i == 0) return 1;
			break;
		}
		if (i < max - 3) line[i++] = ch;
		else
		{
			line[i++] = '\n';
			line[i] = '\0';
			do
			{
				if (!fp.get(ch)) break;
			} while (ch != '\n' && ch != '\0');

			return -1;
		}
	} while (ch != '\n' && ch != '\0');

	// Normalize CRLF files (the original used a Windows text-mode stream).
	if (i > 1 && line[i - 1] == '\n' && line[i - 2] == '\r')
	{
		line[i - 2] = '\n';
		i--;
	}
	else if (i > 0 && line[i - 1] == '\r')
	{
		i--;
	}
	if (ch != '\n') line[i++] = '\n'; // put in a CR if not one already
	line[i] = '\0';
	return 0;
}

LoadResult Assembler::assemble(const std::filesystem::path& path)
{
	std::ifstream asmfile(path, std::ios::binary);
	if (!asmfile.is_open())
	{
		parseError_ = "No se pudo abrir el archivo.";
		return LoadResult::CannotOpen;
	}
	return assemble(asmfile);
}

LoadResult Assembler::assemble(std::istream& asmfile)
{
	constexpr auto MaxLine = 200;
	int errors = 0;
	parseError_.clear();
	int lineptr;
	int gotline;
	int i, j, k;
	char preline[MaxLine + 1];
	char line[MaxLine + 1];

	codeOrData_ = 0;
	codeptr_ = 0;
	dataptr_ = 0;
	codeSymptr_ = 0;
	dataSymptr_ = 0;

	asmfile.clear();
	asmfile.seekg(0, std::ios::beg);

	for (lineptr = 1;; lineptr++)
	{
		gotline = mygets(line, MaxLine, asmfile);
		if (gotline == 1) break;
		if (lineptr == 1 && gotline == 0 &&
		    static_cast<unsigned char>(line[0]) == 0xEF &&
		    static_cast<unsigned char>(line[1]) == 0xBB &&
		    static_cast<unsigned char>(line[2]) == 0xBF)
		{
			std::memmove(line, line + 3, strlen(line + 3) + 1);
		}
		if (gotline == -1)
		{
			errors++;
			setParseError(lineptr, "La línea es demasiado larga.");
			break;
		}
		errors += first_pass(line, lineptr);
		if (errors) break;
		dataptr_ = alignment(static_cast<int>(dataptr_), STEP);
	}

	codeOrData_ = 0;
	codeptr_ = 0;
	dataptr_ = 0;

	if (errors) return LoadResult::FirstPassError; // errors on pass 1

	errors = 0;
	asmfile.clear();
	asmfile.seekg(0, std::ios::beg);

	for (lineptr = 1;; lineptr++)
	{
		if (mygets(preline, MaxLine, asmfile) == 1) break;
		if (lineptr == 1 &&
		    static_cast<unsigned char>(preline[0]) == 0xEF &&
		    static_cast<unsigned char>(preline[1]) == 0xBB &&
		    static_cast<unsigned char>(preline[2]) == 0xBF)
		{
			std::memmove(preline, preline + 3, strlen(preline + 3) + 1);
		}
		preline[strlen(preline) - 1] = 0; // remove CR/LF

		for (i = j = 0;; i++)
		{ // replace Tabs with 2 spaces
			if (preline[i] == '\t')
				for (k = 0; k < 2; k++) line[j++] = ' ';
			else
				line[j++] = preline[i];

			if (preline[i] == 0)
			{ // pad it out with spaces...
				line[j - 1] = ' ';
				for (; j < MaxLine; j++) line[j] = ' ';
				line[MaxLine] = 0;
				break;
			}
		}

		errors += second_pass(line, lineptr);
		dataptr_ = alignment(static_cast<int>(dataptr_), STEP);
	}

	if (errors)
	{
		if (parseError_.empty())
			parseError_ = "Errores detectados en 2da Pasada.\nRevise la sintaxis de las instrucciones.";
		return LoadResult::SecondPassError; // errors on pass 2
	}
	return LoadResult::Success;
}

void Assembler::setParseError(const int line, const std::string& detail)
{
	parseError_ = "Pasada 1 - Error en línea " + std::to_string(line);
	if (!detail.empty()) parseError_ += "\n" + detail;
}

void Assembler::setDataLine(const unsigned index, const char* line)
{
	if (index < datalines_.size())
		datalines_[index] = line ? std::string(line) : std::string();
}

void Assembler::setCodeLine(const unsigned index, const char* line, const int lineNumber)
{
	if (index < codelines_.size())
	{
		codelines_[index] = line ? std::string(line) : std::string();
		codeLineNumbers_[index] = lineNumber;
	}
}


bool Assembler::getcodesym(const char*& ptr, WORD32* m) const {
	return getsym(codeTable_.data(), static_cast<int>(codeSymptr_), ptr, m);
}

bool Assembler::getdatasym(const char*& ptr, WORD32* m) const {
	return getsym(dataTable_.data(), static_cast<int>(dataSymptr_), ptr, m);
}

int Assembler::instruction(const char* start)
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

bool Assembler::directive(const int pass, const char* ptr, const char* line)
{
	bool zero, bs;
	WORD32 num;
	WORD64 fw;
	DOUBLE64 db;
	int k, i;
	int sc;
	BYTE b[10];
	char* iptr;

	if (ptr == nullptr || *ptr != '.') return false;

	for (k = 0;; k++)
	{
		if (directives[k] == nullptr) return false;
		if (!compare(ptr, directives[k])) continue;
		break;
	}
	while (!delimiter(*ptr)) ptr++;
	zero = true;
	switch (k)
	{
	case 0:     // .space
		if (codeOrData_ == CODE) return false;
		if (!getnum(ptr, &num)) return false;
		if (num == 0) return false;
		if (codeOrData_ == DATA)
		{
			if (pass == 2 && dataptr_ <= dataSize_)
				setDataLine(dataptr_ / STEP, line);
			dataptr_ += num;
		}
		return true;
	case 5:     // .ascii
		zero = false;
		[[fallthrough]];
	case 1:     // .asciiz
		if (codeOrData_ == CODE) return false;
		ptr = eatwhite(ptr);
		if (ptr == nullptr) return -1;
		if (*ptr != '"' && *ptr != '\'') return -1;
		sc = *ptr;
		ptr++;
		num = 0;
		iptr = const_cast<char*>(ptr);
		bs = false;
		while (*iptr != sc)
		{
			if (delimiter(*iptr) == ENDLINE) return false;
			if (bs)
			{
				num++;
				bs = false;
			}
			else
			{
				if (*ptr == '\\') bs = true;
				else num++;
			}
			iptr++;
		}
		if (zero) num++;
		if (codeOrData_ == DATA)
		{
			if (pass == 1)
			{
				dataptr_ += num;
				if (dataptr_ > dataSize_) return false;
			}
			if (pass == 2)
			{
				int ch;
				WORD32 m;
				setDataLine(dataptr_ / STEP, line);
				if (zero) *iptr = 0;
				m = 0;
				bs = false;
				while (m < num)
				{
					m++;
					if (bs)
					{
						if (*ptr == 'n') ch = '\n';
						else ch = *ptr;
						if (dataptr_ < dataSize_)
						{
							memory_.dataStats()[dataptr_] = WRITTEN;
							memory_.data()[dataptr_++] = static_cast<BYTE>(ch);
						}
						bs = false;
					}
					else
					{
						if (*ptr == '\\') bs = true;
						else
						{
							if (dataptr_ < dataSize_)
							{
								memory_.dataStats()[dataptr_] = WRITTEN;
								memory_.data()[dataptr_++] = static_cast<BYTE>(*ptr);
							}
						}
					}
					ptr++;
				}
			}
		}
		return true;
	case 2:            // .align
		if (!getnum(ptr, &num)) return false;
		if (num < 2 || num > 16) return false;
		if (codeOrData_ == CODE) return false;
		if (codeOrData_ == DATA)
		{
			dataptr_ = alignment(static_cast<int>(dataptr_), static_cast<int>(num));
			if (pass == 2)
				setDataLine(dataptr_ / STEP, line);
		}
		return true;
	case 3:            // .word
		if (codeOrData_ == CODE) return false;
		if (pass == 1)
		{
			if (codeOrData_ == DATA)
			{
				do {
					dataptr_ += STEP;
				} while ((ptr = skipover(ptr, ',')) != nullptr);
				if (dataptr_ > dataSize_) return false;
			}
		}
		if (pass == 2)
		{
			if (!getfullnum(ptr, &fw)) return false;
			if (codeOrData_ == DATA)
			{
				setDataLine(dataptr_ / STEP, line);
				unpack(fw, b);
				for (i = 0; i < STEP; i++)
				{
					if (dataptr_ >= dataSize_) return false;
					memory_.dataStats()[dataptr_] = WRITTEN;
					memory_.data()[dataptr_++] = b[i];
				}
				while ((ptr = skip(ptr, ',')) != nullptr)
				{
					if (!getfullnum(ptr, &fw)) return false;
					unpack(fw, b);
					for (i = 0; i < STEP; i++)
					{
						if (dataptr_ >= dataSize_) return false;
						memory_.dataStats()[dataptr_] = WRITTEN;
						memory_.data()[dataptr_++] = b[i];
					}
				}
			}
		}
		return true;

	case 10:            // .word32
		if (codeOrData_ == CODE) return false;
		if (pass == 1)
		{
			if (codeOrData_ == DATA)
			{
				do {
					dataptr_ += AssemblyErrorFlag;
				} while ((ptr = skipover(ptr, ',')) != nullptr);
				if (dataptr_ > dataSize_) return false;
			}
		}
		if (pass == 2)
		{
			if (!getdatasym(ptr, &num)) return false;
			if (codeOrData_ == DATA)
			{
				setDataLine(dataptr_ / STEP, line);
				unpack32(num, b);
				for (i = 0; i < 4; i++)
				{
					if (dataptr_ >= dataSize_) return false;
					memory_.dataStats()[dataptr_] = WRITTEN;
					memory_.data()[dataptr_++] = b[i];
				}
				while ((ptr = skip(ptr, ',')) != nullptr)
				{
					if (!getdatasym(ptr, &num)) return false;
					unpack32(num, b);
					for (i = 0; i < 4; i++)
					{
						if (dataptr_ >= dataSize_) return false;
						memory_.dataStats()[dataptr_] = WRITTEN;
						memory_.data()[dataptr_++] = b[i];
					}
				}
			}
		}
		return true;
	case 11:            // .word16
		if (codeOrData_ == CODE) return false;
		if (pass == 1)
		{
			if (codeOrData_ == DATA)
			{
				do {
					dataptr_ += 2;
				} while ((ptr = skipover(ptr, ',')) != nullptr);
				if (dataptr_ > dataSize_) return false;
			}
		}
		if (pass == 2)
		{
			if (!getnum(ptr, &num)) return false;
			if (!in_range(num, 0xffff)) return false;
			if (codeOrData_ == DATA)
			{
				setDataLine(dataptr_ / STEP, line);
				unpack16(static_cast<WORD16>(num), b);
				for (i = 0; i < 2; i++)
				{
					if (dataptr_ >= dataSize_) return false;
					memory_.dataStats()[dataptr_] = WRITTEN;
					memory_.data()[dataptr_++] = b[i];
				}
				while ((ptr = skip(ptr, ',')) != nullptr)
				{
					if (!getnum(ptr, &num)) return false;
					if (!in_range(num, 0xffff)) return false;
					unpack16(static_cast<WORD16>(num), b);
					for (i = 0; i < 2; i++)
					{
						if (dataptr_ >= dataSize_) return false;
						memory_.dataStats()[dataptr_] = WRITTEN;
						memory_.data()[dataptr_++] = b[i];
					}
				}
			}
		}
		return true;

	case 4:            // .byte
		if (codeOrData_ == CODE) return false;
		if (pass == 1)
		{
			if (codeOrData_ == DATA)
			{
				do {
					dataptr_ += 1;
				} while ((ptr = skipover(ptr, ',')) != nullptr);
				if (dataptr_ > dataSize_) return false;
			}
		}
		if (pass == 2)
		{
			if (!getnum(ptr, &num)) return false;
			if (!in_range(num, 0xff)) return false;
			if (codeOrData_ == DATA)
			{
				setDataLine(dataptr_ / STEP, line);
				if (dataptr_ >= dataSize_) return false;
				memory_.dataStats()[dataptr_] = WRITTEN;
				memory_.data()[dataptr_++] = static_cast<unsigned char>(num);
				while ((ptr = skip(ptr, ',')) != nullptr)
				{
					if (!getnum(ptr, &num)) return false;
					if (!in_range(num, 0xff)) return false;
					if (dataptr_ >= dataSize_) return false;
					memory_.dataStats()[dataptr_] = WRITTEN;
					memory_.data()[dataptr_++] = static_cast<unsigned char>(num);
				}
			}
		}
		return true;
	case 6:      // .global
	case 7:      // .data
		codeOrData_ = DATA;
		if (pass == 1)
		{
			if (eatwhite(ptr) != nullptr) return false;
		}
		return true;
	case 12:	// double (64 bits)
		if (codeOrData_ == CODE) return false;
		if (pass == 1)
		{
			if (codeOrData_ == DATA)
			{
				do {
					dataptr_ += STEP;
				} while ((ptr = skipover(ptr, ',')) != nullptr);
				if (dataptr_ > dataSize_) return false;
			}
		}
		if (pass == 2)
		{
			if (!getdouble(ptr, &db.d)) return false;
			if (codeOrData_ == DATA)
			{
				setDataLine(dataptr_ / STEP, line);
				unpack(db.u, b);
				for (i = 0; i < STEP; i++)
				{
					if (dataptr_ >= dataSize_) return false;
					memory_.dataStats()[dataptr_] = WRITTEN;
					memory_.data()[dataptr_++] = b[i];
				}
				while ((ptr = skip(ptr, ',')) != nullptr)
				{
					if (!getdouble(ptr, &db.d)) return false;
					unpack(db.u, b);
					for (i = 0; i < STEP; i++)
					{
						if (dataptr_ >= dataSize_) return false;
						memory_.dataStats()[dataptr_] = WRITTEN;
						memory_.data()[dataptr_++] = b[i];
					}
				}
			}
		}
		return true;

	case 13:
	case 8:      // .text
		codeOrData_ = CODE;
		if (pass == 1)
		{
			if (eatwhite(ptr) != nullptr) return false;
		}
		return true;

	case 9:    // .org
		if (codeOrData_ == DATA)
		{
			if (!getnum(ptr, &num)) return false;
			if (num < dataptr_) return false;
			dataptr_ = alignment(static_cast<int>(num), STEP);
			return true;
		}
		if (codeOrData_ == CODE)
		{
			if (!getnum(ptr, &num)) return false;
			if (num < codeptr_ || num > codeSize_) return false;
			codeptr_ = alignment(static_cast<int>(num), 4);
			return true;
		}
		return false;

	default:
		break;
	}
	return false;
}

// Fill in symbol tables and check for syntax errors.
int Assembler::first_pass(const char* line, const int lineptr)
{
	int len;
	const char* ptr = line;

	ptr = eatwhite(ptr);
	if (ptr == nullptr) return 0;
	if (delimiter(*ptr)) return 0;  /* blank line */

	while ((len = is_symbol(ptr)) > 0)
	{
		if (codeOrData_ == 0)
		{
			setParseError(lineptr);
			return 1;
		}
		if (codeOrData_ == CODE)
		{
			if (codeSymptr_ >= SYMTABSIZE)
			{
				setParseError(lineptr, "La tabla de símbolos de código está llena.");
				return 1;
			}
			codeTable_[codeSymptr_].symb.assign(ptr, static_cast<size_t>(len));
			codeTable_[codeSymptr_].value = codeptr_;
			ptr += len + 1; // skip over the ":"
			codeSymptr_++;
		}
		if (codeOrData_ == DATA)
		{
			if (dataSymptr_ >= SYMTABSIZE)
			{
				setParseError(lineptr, "La tabla de símbolos de datos está llena.");
				return 1;
			}
			dataTable_[dataSymptr_].symb.assign(ptr, static_cast<size_t>(len));
			dataTable_[dataSymptr_].value = dataptr_;
			ptr += len + 1; // skip over the ":"
			dataSymptr_++;
		}
		ptr = eatwhite(ptr);
		if (ptr == nullptr) return 0;
	}
	if (instruction(ptr) >= 0)
	{
		if (codeOrData_ != CODE)
		{
			setParseError(lineptr);
			return 1;
		}
		codeptr_ = alignment(static_cast<int>(codeptr_), 4);
		codeptr_ += 4;
		if (codeptr_ > codeSize_)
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

int Assembler::second_pass(const char* line, int lineptr)
{
	WORD32 w;
	WORD32 op, code_word = 0;
	WORD32 flags = 0;
	BYTE b[4];
	int i, instruct;
	const char* start, * fin;
	int rs, rt, rd, type;
	InstructionType sub;
	bool error = true;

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
			if (ptr != nullptr && codeOrData_ == DATA) return 1;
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
	case InstructionType::Nop:
	case InstructionType::Halt:
		if (eatwhite(ptr) != nullptr) break;
		error = false;
		break;

	case InstructionType::Store:
	case InstructionType::Load:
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
		error = false;
		break;
	case InstructionType::FStore:
	case InstructionType::FLoad:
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
		error = false;
		break;

	case InstructionType::Reg2I:
		rt = getreg(ptr); if (rt < 0) break;
		ptr = skip(ptr, ','); if (eatwhite(ptr) == nullptr) break;
		ptr = eatwhite(ptr);
		rs = getreg(ptr); if (rs < 0) break;
		ptr = skip(ptr, ','); if (eatwhite(ptr) == nullptr) break;
		ptr = eatwhite(ptr);
		if (!getdatasym(ptr, &w)) break;
		if (eatwhite(ptr) != nullptr) break;
		error = false;
		break;

	case InstructionType::Reg1I:
		rt = getreg(ptr); if (rt < 0) break;
		ptr = skip(ptr, ','); if (eatwhite(ptr) == nullptr) break;
		ptr = eatwhite(ptr);
		if (!getdatasym(ptr, &w)) break;
		if (eatwhite(ptr) != nullptr) break;
		error = false;
		break;

	case InstructionType::JReg:
		rt = getreg(ptr); if (rt < 0) break;
		if (eatwhite(ptr) != nullptr) break;
		error = false;
		break;

	case InstructionType::Reg3:
		rd = getreg(ptr); if (rd < 0) break;
		ptr = skip(ptr, ','); if (eatwhite(ptr) == nullptr) break;
		ptr = eatwhite(ptr);
		rs = getreg(ptr); if (rs < 0) break;
		ptr = skip(ptr, ','); if (eatwhite(ptr) == nullptr) break;
		ptr = eatwhite(ptr);
		rt = getreg(ptr); if (rt < 0) break;
		if (eatwhite(ptr) != nullptr) break;
		error = false;
		break;

	case InstructionType::Reg3F:
		rd = fgetreg(ptr); if (rd < 0) break;
		ptr = skip(ptr, ','); if (eatwhite(ptr) == nullptr) break;
		ptr = eatwhite(ptr);
		rs = fgetreg(ptr); if (rs < 0) break;
		ptr = skip(ptr, ','); if (eatwhite(ptr) == nullptr) break;
		ptr = eatwhite(ptr);
		rt = fgetreg(ptr); if (rt < 0) break;
		if (eatwhite(ptr) != nullptr) break;
		error = false;
		break;

	case InstructionType::Reg2F:
		rd = fgetreg(ptr); if (rd < 0) break;
		ptr = skip(ptr, ','); if (eatwhite(ptr) == nullptr) break;
		ptr = eatwhite(ptr);
		rs = fgetreg(ptr); if (rs < 0) break;
		if (eatwhite(ptr) != nullptr) break;
		error = false;
		break;

	case InstructionType::Reg2C:
		rs = fgetreg(ptr); if (rs < 0) break;
		ptr = skip(ptr, ','); if (eatwhite(ptr) == nullptr) break;
		ptr = eatwhite(ptr);
		rt = fgetreg(ptr); if (rt < 0) break;
		if (eatwhite(ptr) != nullptr) break;
		error = false;
		break;

	case InstructionType::RegId:
	case InstructionType::RegDI:
		rt = getreg(ptr); if (rt < 0) break;
		ptr = skip(ptr, ','); if (eatwhite(ptr) == nullptr) break;
		ptr = eatwhite(ptr);
		rd = fgetreg(ptr); if (rd < 0) break;
		if (eatwhite(ptr) != nullptr) break;
		error = false;
		break;

	case InstructionType::Reg2S:
		rd = getreg(ptr); if (rd < 0) break;
		ptr = skip(ptr, ','); if (eatwhite(ptr) == nullptr) break;
		ptr = eatwhite(ptr);
		rs = getreg(ptr); if (rs < 0) break;
		ptr = skip(ptr, ','); if (eatwhite(ptr) == nullptr) break;
		ptr = eatwhite(ptr);
		if (!getdatasym(ptr, &flags)) break;
		if (eatwhite(ptr) != nullptr) break;
		error = false;
		break;

	case InstructionType::Jump:
	case InstructionType::Bc:
		if (!getcodesym(ptr, &w)) break;
		w -= (codeptr_ + 4);   /* relative jump */
		w = static_cast<SIGNED32>(w) / 4;
		if (eatwhite(ptr) != nullptr) break;
		error = false;
		break;

	case InstructionType::Branch:
		rt = getreg(ptr); if (rt < 0) break;
		ptr = skip(ptr, ','); if (eatwhite(ptr) == nullptr) break;
		ptr = eatwhite(ptr);
		rs = getreg(ptr); if (rs < 0) break;
		ptr = skip(ptr, ','); if (eatwhite(ptr) == nullptr) break;
		ptr = eatwhite(ptr);
		if (!getcodesym(ptr, &w)) break;
		w -= (codeptr_ + 4);
		w = static_cast<SIGNED32>(w) / 4;
		if (eatwhite(ptr) != nullptr) break;
		error = false;
		break;

	case InstructionType::JRegN:
		rt = getreg(ptr); if (rt < 0) break;
		ptr = skip(ptr, ','); if (eatwhite(ptr) == nullptr) break;
		ptr = eatwhite(ptr);
		if (!getcodesym(ptr, &w)) break;
		w -= (codeptr_ + 4);
		w = static_cast<SIGNED32>(w) / 4;
		if (eatwhite(ptr) != nullptr) break;
		error = false;
		break;

	default:
		error = false;
		break;
	}

	if (!error) switch (type)
	{
	case I_TYPE:
		if (in_range(w, 0xffff))
			code_word = (op | rs << 21 | rt << 16 | (w & 0xffff));
		else error = true;
		break;
	case R_TYPE:
		if (in_range(flags, 0x1F))
			code_word = (op | rs << 21 | rt << 16 | rd << 11 | flags << 6);
		else error = true;
		break;
	case J_TYPE:
		if (in_range(w, 0x3ffffff)) code_word = (op | (w & 0x3ffffff));
		else error = true;
		break;
	case F_TYPE:
		code_word = (op | rs << 11 | rt << 16 | rd << 6);
		break;
	case M_TYPE:
		code_word = (op | rt << 16 | rd << 11);
		break;
	case B_TYPE:
		if (in_range(w, 0xffff)) code_word = (op | (w & 0xffff));
		else error = true;
		break;
	}

	codeptr_ = alignment(static_cast<int>(codeptr_), 4);

	int ret_val = 0;
	if (error)
	{
		code_word = 0;
		if (codeptr_ < codeSize_) memory_.codeStats()[codeptr_] = AssemblyErrorFlag;
		ret_val = 1;
		parseError_ = "Pasada 2 - Error en línea " + std::to_string(lineptr) +
			"\nInstrucción inválida o mal formada.";
	}

	if (ptr == nullptr)
	{
		if (codeptr_ / 4 < assembly_.size())
		{
			assembly_[codeptr_ / 4].clear();
			mnemonic_[codeptr_ / 4].clear();
		}
	}
	else
	{
		const char* end;
		end = ptr;
		int len = static_cast<int>(end - start);
		if (len > 25) len = 25;
		if (codeptr_ / 4 < assembly_.size())
			assembly_[codeptr_ / 4].assign(start, static_cast<size_t>(len));

		len = static_cast<int>(fin - start);
		if (len > 7) len = 7;
		std::string str1(start, static_cast<size_t>(len));
		for (char& c : str1)
			c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
		if (codeptr_ / 4 < mnemonic_.size())
			mnemonic_[codeptr_ / 4] = str1;
	}

	setCodeLine(codeptr_ / 4, line, lineptr);
	unpack32(code_word, b);
	for (i = 0; i < 4; i++)
	{
		if (codeptr_ >= codeSize_) break;
		memory_.code()[codeptr_++] = b[i];
	}

	return ret_val;
}


} // namespace qtmips64
