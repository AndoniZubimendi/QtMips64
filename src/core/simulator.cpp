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

constexpr auto MAX_LINE = 200;

namespace {

std::string pathUtf8(const std::filesystem::path& path)
{
#if defined(__cpp_char8_t)
	const auto value = path.u8string();
	return std::string(reinterpret_cast<const char*>(value.data()), value.size());
#else
	return path.u8string();
#endif
}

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

Simulator::Simulator()
{
	init_processor(&cpu, static_cast<int>(CODESIZE), static_cast<int>(DATASIZE));
	init_pipeline(&pipe, static_cast<int>(ADD_LATENCY),
	              static_cast<int>(MUL_LATENCY), static_cast<int>(DIV_LATENCY));

	allocateMemory();

	cpu.status = RUNNING;
	cpu.Terminal.clear();
	cpu.nlines = 0;
	cpu.ncols = 0;
	cpu.drawit = FALSE;
	cpu.keyboard = 0;
	cpu.fp_cc = FALSE;

	clear();
	statusText = "Listo";
}

Simulator::~Simulator() = default;

void Simulator::allocateMemory()
{
	codeMem_.assign(CODESIZE, 0);
	cstatMem_.assign(CODESIZE, 0);
	dataMem_.assign(DATASIZE, 0);
	dstatMem_.assign(DATASIZE, 0);
	screenMem_.assign(GBYTES, MIPS_WHITE);

	codelines.assign(CODESIZE / 4, std::string());
	assembly.assign(CODESIZE / 4, std::string());
	mnemonic.assign(CODESIZE / 4, std::string());
	datalines.assign(DATASIZE / STEP, std::string());

	cpu.codesize = CODESIZE;
	cpu.datasize = DATASIZE;
	bindProcessorPointers();
}

void Simulator::bindProcessorPointers()
{
	cpu.code = codeMem_;
	cpu.cstat = cstatMem_;
	cpu.data = dataMem_;
	cpu.dstat = dstatMem_;
	cpu.screen = screenMem_;
}

void Simulator::clear()
{
	cycles = instructions = loads = stores = 0;
	branch_taken_stalls = branch_misprediction_stalls = 0;
	raw_stalls = waw_stalls = war_stalls = structural_stalls = 0;
	cpu.PC = 0;
	entries = 1;
	offset = 0;
	history[0].IR = 0;
	history[0].start_cycle = 0;
	history[0].status[0].stage = IFETCH;
	history[0].status[0].substage = 0;
	history[0].status[0].cause = 0;
	multi = 5;
	stall_type = stalls = amount = 0;
}

void Simulator::resetState()
{
	init_pipeline(&pipe, static_cast<int>(ADD_LATENCY),
	              static_cast<int>(MUL_LATENCY), static_cast<int>(DIV_LATENCY));

	cpu.PC = 0;
	for (unsigned i = 0; i < 64; i++)
	{
		cpu.rreg[i].val = cpu.wreg[i].val = 0;
		cpu.rreg[i].source = cpu.wreg[i].source = FROM_REGISTER;
	}
	std::fill(cstatMem_.begin(), cstatMem_.end(), BYTE(0));
	cpu.status = RUNNING;
	clear();
	for (unsigned i = 0; i < 16; i++) cpu.mm[i] = 0;
	std::fill(screenMem_.begin(), screenMem_.end(), MIPS_WHITE);
	cpu.Terminal.clear();
	cpu.nlines = 0;
	cpu.ncols = 0;
	cpu.drawit = FALSE;
	cpu.keyboard = 0;
	cpu.fp_cc = FALSE;
	inputLine_.clear();
	statusText = "Listo";
	errorText_.clear();
}

void Simulator::reset()
{
	resetState();
}

void Simulator::fullReset()
{
	std::fill(dataMem_.begin(), dataMem_.end(), BYTE(0));
	std::fill(dstatMem_.begin(), dstatMem_.end(), BYTE(0));
	for (auto& line : datalines) line.clear();
	resetState();
}

void Simulator::setArchitecture(unsigned codeBits, unsigned dataBits,
                                 unsigned addLatency, unsigned mulLatency,
                                 unsigned divLatency)
{
	CODESIZE = 1u << std::clamp(codeBits, 8u, 13u);
	DATASIZE = 1u << std::clamp(dataBits, 4u, 11u);
	ADD_LATENCY = std::clamp(addLatency, 2u, 8u);
	MUL_LATENCY = std::clamp(mulLatency, 2u, 8u);
	DIV_LATENCY = std::clamp(divLatency, 10u, 30u);

	forwarding = true;
	delay_slot = false;
	branch_target_buffer = false;

	init_processor(&cpu, static_cast<int>(CODESIZE), static_cast<int>(DATASIZE));
	init_pipeline(&pipe, static_cast<int>(ADD_LATENCY),
	              static_cast<int>(MUL_LATENCY), static_cast<int>(DIV_LATENCY));
	allocateMemory();
	clear();
	codeptr = dataptr = code_symptr = data_symptr = 0;
	CODEORDATA = 0;
	cpu.status = RUNNING;
	cpu.Terminal.clear();
	cpu.nlines = 0;
	cpu.ncols = 0;
	cpu.drawit = FALSE;
	cpu.keyboard = 0;
	cpu.fp_cc = FALSE;
	for (unsigned i = 0; i < 16; i++) cpu.mm[i] = 0;
	inputLine_.clear();
	statusText = "Arquitectura actualizada";
}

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

// This function reads a line even if not terminated by CR/LF.
int Simulator::mygets(char* line, int max, std::istream& fp)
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

int Simulator::loadFile(const std::filesystem::path& path, std::string* error)
{
	int res = openfile(path);

	if (res != 0)
	{
		lastFile.clear();
		errorText_ = parseError_;
		if (errorText_.empty())
		{
			switch (res)
			{
			case 1: errorText_ = "No se pudo abrir el archivo."; break;
			case 2: errorText_ = "Errores detectados en 1ra Pasada."; break;
			case 3: errorText_ = "Errores detectados en 2da Pasada."; break;
			default: errorText_ = "Error desconocido al cargar el archivo."; break;
			}
		}
		if (error) *error = errorText_;
		statusText = "Error al cargar el archivo";
		return res;
	}

	lastFile = path;
	errorText_.clear();
	statusText = "Archivo cargado - " + pathUtf8(lastFile);
	if (error) error->clear();
	return 0;
}

int Simulator::reload(std::string* error)
{
	if (lastFile.empty())
	{
		if (error) error->clear();
		return 0;
	}
	return loadFile(lastFile, error);
}

int Simulator::openfile(const std::filesystem::path& path)
{
	unsigned i;
	int res;

	resetState();

	std::fill(dataMem_.begin(), dataMem_.end(), BYTE(0));
	std::fill(dstatMem_.begin(), dstatMem_.end(), BYTE(0));
	std::fill(codeMem_.begin(), codeMem_.end(), BYTE(0));
	std::fill(cstatMem_.begin(), cstatMem_.end(), BYTE(0));
	for (i = 0; i < 16; i++) cpu.mm[i] = 0;
	std::fill(screenMem_.begin(), screenMem_.end(), MIPS_WHITE);
	cpu.Terminal.clear();
	cpu.nlines = 0;
	cpu.ncols = 0;
	cpu.drawit = FALSE;
	cpu.keyboard = 0;

	for (auto& line : codelines) line.clear();
	for (auto& line : assembly) line.clear();
	for (auto& line : mnemonic) line.clear();
	for (auto& line : datalines) line.clear();

	parseError_.clear();
	if (path.empty())
	{
		parseError_ = "No se especificó ningún archivo.";
		return 1;
	}

	res = openit(path);
	if (res > 0)
	{
		statusText.clear();
		return res;
	}

	return res;
}

int Simulator::openit(const std::filesystem::path& path)
{
	int errors;
	int lineptr;
	int gotline;
	int i, j, k;
	char preline[MAX_LINE + 1];
	char line[MAX_LINE + 1];

	errors = 0;
	CODEORDATA = 0;
	codeptr = 0;
	dataptr = 0;
	code_symptr = 0;
	data_symptr = 0;

	std::ifstream asmfile(path, std::ios::binary);
	if (!asmfile.is_open())
	{
		parseError_ = "No se pudo abrir el archivo " + pathUtf8(path);
		return 1;
	}

	for (lineptr = 1;; lineptr++)
	{
		gotline = mygets(line, MAX_LINE, asmfile);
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
		dataptr = alignment(static_cast<int>(dataptr), STEP);
	}
	asmfile.close();

	CODEORDATA = 0;
	codeptr = 0;
	dataptr = 0;

	if (errors) return 2; // errors on pass 1

	errors = 0;
	asmfile.open(path, std::ios::binary);
	if (!asmfile.is_open())
	{
		parseError_ = "No se pudo abrir el archivo " + pathUtf8(path);
		return 1;
	}

	for (lineptr = 1;; lineptr++)
	{
		if (mygets(preline, MAX_LINE, asmfile) == 1) break;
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
				for (; j < MAX_LINE; j++) line[j] = ' ';
				line[MAX_LINE] = 0;
				break;
			}
		}

		errors += second_pass(line, lineptr);
		dataptr = alignment(static_cast<int>(dataptr), STEP);
	}
	asmfile.close();

	if (errors)
	{
		if (parseError_.empty())
			parseError_ = "Errores detectados en 2da Pasada.\nRevise la sintaxis de las instrucciones.";
		return 3; // errors on pass 2
	}
	return 0;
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

void Simulator::check_stalls(int status, const char* str, int rawreg, std::string& txt)
{
	std::string mess;
	if (status == RAW)
	{
		raw_stalls++;
		mess = "  Atasco RAW en " + std::string(str) + " (";
		mess += rawreg < 32 ? "R" + std::to_string(rawreg)
		                    : "F" + std::to_string(rawreg - 32);
		mess += ")";
		txt += mess;
	}
	if (status == WAW)
	{
		waw_stalls++;
		mess = "  Atasco WAW en " + std::string(str) + " (";
		mess += rawreg < 32 ? "R" + std::to_string(rawreg)
		                    : "F" + std::to_string(rawreg - 32);
		mess += ")";
		txt += mess;
	}
	if (status == WAR)
	{
		war_stalls++;
		mess = "  Atasco WAR en " + std::string(str) + " (";
		mess += rawreg < 32 ? "R" + std::to_string(rawreg)
		                    : "F" + std::to_string(rawreg - 32);
		mess += ")";
		txt += mess;
	}
}

void Simulator::process_result(RESULT* result, BOOL show)
{
	std::string txt;

	if (result->WB == OK || result->WB == HALTED) instructions++;
	if (!delay_slot && result->ID == BRANCH_TAKEN_STALL)
	{
		branch_taken_stalls++;
		txt += "  Atasco Branch Taken";
	}
	if (result->ID == BRANCH_MISPREDICTED_STALL)
	{
		branch_misprediction_stalls++;
		txt += "  Atasco Branch Misprediction";
	}

	if (result->MEM == LOADS || result->MEM == DATA_ERR) loads++;
	if (result->MEM == STORES) stores++;

	check_stalls(result->ID, "ID", result->idrr, txt);
	check_stalls(result->EX, "EX", result->exrr, txt);
	check_stalls(result->ADDER[0], "ADD", result->addrr, txt);
	check_stalls(result->MULTIPLIER[0], "MUL", result->mulrr, txt);
	check_stalls(result->DIVIDER, "DIV", result->divrr, txt);
	check_stalls(result->MEM, "MEM", result->memrr, txt);

	if (result->MEM != RAW)
	{
		// WinMIPS64 oficial no cuenta los STALLED de ID como estructurales:
		// son backpressure de un atasco de datos en EX/MEM.
		if (result->EX == STALLED)
		{
			structural_stalls++;
			txt += "  Atasco Estructural en EX";
		}
		if (result->DIVIDER == STALLED)
		{
			structural_stalls++;
			txt += "  Atasco Estructural en FP-DIV";
		}
		if (result->MULTIPLIER[MUL_LATENCY - 1] == STALLED)
		{
			structural_stalls++;
			txt += "  Atasco Estructural en FP-MUL";
		}
		if (result->ADDER[ADD_LATENCY - 1] == STALLED)
		{
			structural_stalls++;
			txt += "  Atasco Estructural en FP-ADD";
		}
	}
	if (result->IF == NO_SUCH_CODE_MEMORY)
	{
		txt += "  No existe esa dirección de código!";
		cpu.status = HALTED;
	}
	if (result->EX == INTEGER_OVERFLOW)
		txt += "  Desbordamiento de número entero!";
	if (result->DIVIDER == DIVIDE_BY_ZERO)
		txt += "  División por Cero en DIV!";
	if (result->MEM == DATA_ERR)
		txt += "  Memoria no inicializada en MEM!";
	if (result->MEM == NO_SUCH_DATA_MEMORY)
		txt += "  No existe esa dirección de datos!";
	if (result->MEM == DATA_MISALIGNED)
		txt += "  Error Fatal - LOAD/STORE de memoria mal alineado!";

	if (show)
		statusText = txt.empty() ? "Listo" : txt;
}

int Simulator::update_io(processor* cpuarg)
{
	WORD32 func = loadRaw<WORD32>(&cpuarg->mm[0]);
	int i, x, y, nlines, ncols, status = 0;

	if (!func) return status;

	char txt[64];
	DOUBLE64 fp;
	fp.u = loadRaw<WORD64>(&cpuarg->mm[8]);

	switch (func)
	{
	case static_cast<WORD32>(1):
		snprintf(txt, sizeof(txt), "%llu\n", static_cast<unsigned long long>(fp.u));
		cpuarg->Terminal += txt;
		break;
	case static_cast<WORD32>(2):
		snprintf(txt, sizeof(txt), "%lld\n", static_cast<long long>(fp.s));
		cpuarg->Terminal += txt;
		break;
	case static_cast<WORD32>(3):
		snprintf(txt, sizeof(txt), "%lf\n", fp.d);
		cpuarg->Terminal += txt;
		break;
	case static_cast<WORD32>(4):
		if (fp.u < cpuarg->datasize)
		{
			WORD64 max = cpuarg->datasize - fp.u;
			const char* p = reinterpret_cast<const char*>(&cpuarg->data[fp.u]);
			WORD64 n = 0;
			while (n < max && p[n] != 0) n++;
			cpuarg->Terminal.append(p, static_cast<size_t>(n));
		}
		break;

	case static_cast<WORD32>(5):
		y = static_cast<int>((fp.u >> 32) & 255);
		x = static_cast<int>((fp.u >> 40) & 255);
		cpuarg->drawit = TRUE;
		if (x < GSXY && y < GSXY)
			cpuarg->screen[GSXY * y + x] = static_cast<WORD32>(fp.u);
		break;
	case static_cast<WORD32>(6):
		cpuarg->Terminal.clear();
		cpuarg->nlines = 0;
		break;
	case static_cast<WORD32>(7):
		for (i = 0; i < GBYTES; i++) cpuarg->screen[i] = MIPS_WHITE;
		cpuarg->drawit = FALSE;
		break;
	case static_cast<WORD32>(8):
		cpuarg->keyboard = 1;
		status = 1;
		break;
	case static_cast<WORD32>(9):
		cpuarg->keyboard = 2;
		status = 1;
		break;
	default:
		break;
	}

	nlines = 0;
	ncols = 0;
	for (i = 0; i < static_cast<int>(cpuarg->Terminal.size()); i++)
	{
		if (cpuarg->Terminal[static_cast<size_t>(i)] == '\n')
		{
			nlines++;
			ncols = 0;
		}
		else
			ncols++;
	}
	cpuarg->nlines = static_cast<WORD32>(nlines);
	cpuarg->ncols = static_cast<WORD32>(ncols);

	storeRaw<WORD32>(&cpuarg->mm[0], WORD32(0));
	return status;
}

void Simulator::refreshTerminalMetrics()
{
	int nlines = 0;
	int ncols = 0;
	for (char c : cpu.Terminal)
	{
		if (c == '\n')
		{
			nlines++;
			ncols = 0;
		}
		else
			ncols++;
	}
	cpu.nlines = static_cast<WORD32>(nlines);
	cpu.ncols = static_cast<WORD32>(ncols);
}

bool Simulator::inputChar(unsigned int nChar)
{
	if (cpu.keyboard == 2)
	{
		cpu.mm[8] = static_cast<BYTE>(nChar);
		cpu.keyboard = 0;
		statusText = "Listo";
		bool resume = restart;
		restart = false;
		return resume;
	}

	if (cpu.keyboard == 1)
	{
		if (nChar == 13)
		{
			DOUBLE64 number;
			if (inputLine_.find('.') != std::string::npos)
				number.d = atof(inputLine_.c_str());
			else
				number.s = static_cast<SIGNED64>(strtoint64(
					const_cast<const char*>(inputLine_.c_str()), nullptr, 10));
			storeRaw<WORD64>(&cpu.mm[8], number.u);
			inputLine_.clear();
			cpu.Terminal += '\n';
			cpu.keyboard = 0;
			refreshTerminalMetrics();
			statusText = "Listo";
			bool resume = restart;
			restart = false;
			return resume;
		}

		if (nChar == 8)
		{
			if (!inputLine_.empty())
			{
				inputLine_.pop_back();
				if (!cpu.Terminal.empty()) cpu.Terminal.pop_back();
				refreshTerminalMetrics();
			}
			return false;
		}

		if (nChar >= 32 && nChar < 256)
		{
			inputLine_ += static_cast<char>(nChar);
			cpu.Terminal += static_cast<char>(nChar);
			refreshTerminalMetrics();
		}
		return false;
	}

	return false;
}

void Simulator::toggleBreakpoint(WORD32 address)
{
	if (address >= CODESIZE) return;
	if ((cpu.cstat[address] & 1) == 0)
	{
		statusText = "Asignando Break-Point";
		cpu.cstat[address] |= 1;
	}
	else
	{
		statusText = "Eliminando Break-Point";
		cpu.cstat[address] &= 0xfe;
	}
}

static bool isDataHazard(int status)
{
	return status == RAW || status == WAW || status == WAR;
}

// Un STALLED en ID suele ser backpressure de un atasco de datos en una etapa
// posterior.  Para el gráfico de ciclos conviene conservar el RAW/WAW/WAR real
// en lugar del STALLED genérico.
static int idHistoryCause(const RESULT* result)
{
	if (result->ID != STALLED) return result->ID;

	if (isDataHazard(result->EX)) return result->EX;
	if (isDataHazard(result->MEM)) return result->MEM;
	if (isDataHazard(result->DIVIDER)) return result->DIVIDER;

	for (int i = 0; i < 10; ++i)
	{
		if (isDataHazard(result->ADDER[i])) return result->ADDER[i];
		if (isDataHazard(result->MULTIPLIER[i])) return result->MULTIPLIER[i];
	}
	return STALLED;
}

void Simulator::update_history(pipeline* pipearg, processor* cpuarg, RESULT* result)
{
	int substage, stage;
	unsigned int i, cc;
	WORD32 previous;
	BOOL passed;
	const int idCause = idHistoryCause(result);

	if (result->MEM != RAW)
	{
		if (result->EX == STALLED) result->EX = STRUCTURAL;
		if (result->DIVIDER == STALLED) result->DIVIDER = STRUCTURAL;
		if (result->MULTIPLIER[MUL_LATENCY - 1] == STALLED)
			result->MULTIPLIER[MUL_LATENCY - 1] = STRUCTURAL;
		if (result->ADDER[ADD_LATENCY - 1] == STALLED)
			result->ADDER[ADD_LATENCY - 1] = STRUCTURAL;
	}

	for (i = 0; i < entries; i++)
	{
		previous = history[i].IR;
		cc = cycles - history[i].start_cycle;
		if (cc == 0 || cc >= 500) continue; // guard against history overflow
		stage = history[i].status[cc - 1].stage;
		substage = history[i].status[cc - 1].substage;

		switch (stage)
		{
		case IFETCH:
			if (pipearg->if_id.active)
			{
				if (pipearg->if_id.IR == previous)
				{
					history[i].status[cc].stage = IDECODE;
					history[i].status[cc].cause = 0;
				}
				else
				{
					history[i].status[cc].stage = IFETCH;
					history[i].status[cc].cause = static_cast<BYTE>(result->IF);
				}
			}
			else
			{
				history[i].status[cc].stage = 0;
				history[i].status[cc].cause = 0;
			}
			break;
		case IDECODE:
			passed = FALSE;
			if (pipearg->integer.active && pipearg->integer.IR == previous &&
			    result->ID != STALLED)
			{
				passed = TRUE;
				history[i].status[cc].stage = INTEX;
				history[i].status[cc].cause = 0;
			}
			if (pipearg->m[0].active && pipearg->m[0].IR == previous &&
			    result->ID != STALLED)
			{
				passed = TRUE;
				history[i].status[cc].stage = MULEX;
				history[i].status[cc].substage = 0;
				history[i].status[cc].cause = 0;
			}
			if (pipearg->a[0].active && pipearg->a[0].IR == previous &&
			    result->ID != STALLED)
			{
				passed = TRUE;
				history[i].status[cc].stage = ADDEX;
				history[i].status[cc].substage = 0;
				history[i].status[cc].cause = 0;
			}
			if (pipearg->div.active && pipearg->div.IR == previous &&
			    result->ID != STALLED)
			{
				passed = TRUE;
				history[i].status[cc].stage = DIVEX;
				history[i].status[cc].cause = 0;
			}
			if (!passed)
			{
				history[i].status[cc].stage = IDECODE;
				history[i].status[cc].cause = static_cast<BYTE>(idCause);
			}
			break;
		case INTEX:
			if (pipearg->ex_mem.active && pipearg->ex_mem.IR == previous)
			{
				history[i].status[cc].stage = MEMORY;
				history[i].status[cc].cause = 0;
			}
			else
			{
				history[i].status[cc].stage = INTEX;
				history[i].status[cc].cause = static_cast<BYTE>(result->EX);
			}
			break;

		case MULEX:
			if (substage == pipearg->MUL_LATENCY - 1)
			{
				if (pipearg->ex_mem.active && pipearg->ex_mem.IR == previous)
				{
					history[i].status[cc].stage = MEMORY;
					history[i].status[cc].cause = 0;
				}
				else
				{
					history[i].status[cc].stage = MULEX;
					history[i].status[cc].substage = static_cast<BYTE>(substage);
					history[i].status[cc].cause =
						static_cast<BYTE>(result->MULTIPLIER[MUL_LATENCY - 1]);
				}
			}
			else
			{
				if (pipearg->m[substage + 1].active &&
				    pipearg->m[substage + 1].IR == previous)
				{
					history[i].status[cc].stage = MULEX;
					history[i].status[cc].substage = static_cast<BYTE>(substage + 1);
					history[i].status[cc].cause = 0;
				}
				else
				{
					history[i].status[cc].stage = MULEX;
					history[i].status[cc].substage = static_cast<BYTE>(substage);
					history[i].status[cc].cause =
						static_cast<BYTE>(result->MULTIPLIER[substage]);
				}
			}
			break;

		case ADDEX:
			if (substage == pipearg->ADD_LATENCY - 1)
			{
				if (pipearg->ex_mem.active && pipearg->ex_mem.IR == previous)
				{
					history[i].status[cc].stage = MEMORY;
					history[i].status[cc].cause = 0;
				}
				else
				{
					history[i].status[cc].stage = ADDEX;
					history[i].status[cc].substage = static_cast<BYTE>(substage);
					history[i].status[cc].cause =
						static_cast<BYTE>(result->ADDER[ADD_LATENCY - 1]);
				}
			}
			else
			{
				if (pipearg->a[substage + 1].active &&
				    pipearg->a[substage + 1].IR == previous)
				{
					history[i].status[cc].stage = ADDEX;
					history[i].status[cc].substage = static_cast<BYTE>(substage + 1);
					history[i].status[cc].cause = 0;
				}
				else
				{
					history[i].status[cc].stage = ADDEX;
					history[i].status[cc].substage = static_cast<BYTE>(substage);
					history[i].status[cc].cause =
						static_cast<BYTE>(result->ADDER[substage]);
				}
			}
			break;
		case DIVEX:
			if (pipearg->ex_mem.active && pipearg->ex_mem.IR == previous)
			{
				history[i].status[cc].stage = MEMORY;
				history[i].status[cc].cause = 0;
			}
			else
			{
				history[i].status[cc].stage = DIVEX;
				history[i].status[cc].cause = static_cast<BYTE>(result->DIVIDER);
			}
			break;

		case MEMORY:
			if (pipearg->mem_wb.active && pipearg->mem_wb.IR == previous)
			{
				history[i].status[cc].stage = WRITEB;
				history[i].status[cc].cause = 0;
			}
			else
			{
				history[i].status[cc].stage = MEMORY;
				history[i].status[cc].cause = static_cast<BYTE>(result->MEM);
			}
			break;

		case WRITEB:
			history[i].status[cc].stage = 0;
			history[i].status[cc].cause = 0;
			break;

		default:
			history[i].status[cc].stage = 0;
			history[i].status[cc].cause = 0;
		}
	}

	// make a new entry
	if ((result->ID == OK || result->ID == EMPTY ||
	     cpuarg->PC != history[entries - 1].IR) && pipearg->active &&
	    entries < 50)
	{
		history[entries].IR = cpuarg->PC;
		history[entries].status[0].stage = IFETCH;
		history[entries].status[0].cause = 0;
		history[entries].start_cycle = cycles;
		entries++;
	}
	if (entries == 50)
	{
		entries--;
		for (i = 0; i < entries; i++)
			history[i] = history[i + 1];
	}
}

int Simulator::one_cycle(pipeline* pipearg, processor* cpuarg, BOOL show)
{
	int status = 0;
	RESULT result{};

	if (cpuarg->status == HALTED) return HALTED;

	status = clock_tick(pipearg, cpuarg, forwarding, delay_slot,
	                    branch_target_buffer, &result);

	cycles++;
	process_result(&result, show);
	update_history(pipearg, cpuarg, &result);
	if (update_io(cpuarg)) return WAITING_FOR_INPUT;
	if (status == HALTED)
	{
		cpuarg->status = HALTED;
		return HALTED;
	}

	return status;
}

int Simulator::step(bool showStatus)
{
	if (cpu.status == HALTED)
	{
		if (showStatus) statusText = "Simulación finalizada";
		return HALTED;
	}

	int status = one_cycle(&pipe, &cpu, showStatus ? TRUE : FALSE);
	if (status == WAITING_FOR_INPUT)
		statusText = "Esperando Entrada";
	return status;
}

int Simulator::stepMulti(int count, bool showStatus)
{
	int status = 0;
	simulation_running = true;
	for (int i = 0; i < count - 1; i++)
	{
		status = one_cycle(&pipe, &cpu, FALSE);
		if (status) break;
	}
	if (status == 0)
		status = one_cycle(&pipe, &cpu, showStatus ? TRUE : FALSE);

	if (status == WAITING_FOR_INPUT)
		statusText = "Esperando Entrada";

	simulation_running = false;
	return status;
}

} // namespace qtmips64
