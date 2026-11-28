#pragma once

//
// Portable core types for QtMips64, a Qt6 port of WinMIPS64.
//
// The original project used the MFC/Windows typedefs (WORD32 = unsigned long,
// BOOL = int, CString, ...).  WORD32 must be exactly 32 bits on every
// platform; BOOL was replaced by plain bool in this port.
// platform, so this header uses the fixed width types from <cstdint>.
//

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <span>
#include <string>

namespace qtmips64 {

constexpr auto READ = 0;
constexpr auto WRITE = 1;
constexpr auto BOTH = 2;

constexpr auto ENDLINE = 1;
constexpr auto SPACE = 2;
constexpr auto COMMENT = 3;

constexpr auto VACANT = 0;
constexpr auto WRITTEN = 1;

enum class ProcessorStatus : std::uint8_t
{
	Running = 0,
	Stopped = 1,
	Halted = 4
};

constexpr auto INT = 0;
constexpr auto ADD = 1;
constexpr auto MUL = 2;
constexpr auto DIV = 3;

// Pipeline stages.

enum class Stage : std::uint8_t
{
	None = 0,
	Fetch = 1,
	Decode = 2,
	IntEx = 3,
	AddEx = 4,
	MulEx = 5,
	DivEx = 6,
	Memory = 7,
	WriteBack = 8
};

using BYTE = std::uint8_t;
using WORD16 = std::uint16_t;
using WORD32 = std::uint32_t;
using WORD64 = std::uint64_t;

using SIGNED16 = std::int16_t;
using SIGNED32 = std::int32_t;
using SIGNED64 = std::int64_t;

using DWORD32 = std::uint32_t;

inline constexpr std::size_t RegisterCount = 64;
inline constexpr std::size_t FpRegisterOffset = 32;
inline constexpr std::size_t PipelineStageCount = 10;
inline constexpr std::size_t HistoryEntryLimit = 50;
inline constexpr std::size_t HistoryCycleLimit = 500;
inline constexpr std::size_t MmioSize = 16;
inline constexpr WORD32 MmioBase = 0x10000;

// Bits stored in processor::cstat.
inline constexpr BYTE BreakpointFlag = 0x01;
inline constexpr BYTE BranchPredictedFlag = 0x02;
inline constexpr BYTE AssemblyErrorFlag = 0x04;

constexpr WORD32 makeRgb(const int r, const int g, const int b)
{
	return (static_cast<WORD32>(r & 0xff) << 16) |
	       (static_cast<WORD32>(g & 0xff) << 8) |
	        static_cast<WORD32>(b & 0xff);
}

constexpr WORD32 MIPS_WHITE   = makeRgb(255, 255, 255);
constexpr WORD32 MIPS_BLACK   = makeRgb(0, 0, 0);
constexpr WORD32 MIPS_GREY    = makeRgb(128, 128, 128);
constexpr WORD32 MIPS_YELLOW  = makeRgb(255, 255, 0);

constexpr WORD32 MIPS_CYAN    = makeRgb(0, 255, 255);
constexpr WORD32 MIPS_RED     = makeRgb(255, 0, 0);
constexpr WORD32 MIPS_GREEN   = makeRgb(0, 255, 0);
constexpr WORD32 MIPS_BLUE    = makeRgb(0, 0, 255);
constexpr WORD32 MIPS_MAGENTA = makeRgb(255, 0, 255);

constexpr WORD32 MIPS_DGREEN  = makeRgb(0, 128, 0);
constexpr WORD32 MIPS_DCYAN   = makeRgb(0, 128, 128);
constexpr WORD32 MIPS_DYELLOW = makeRgb(128, 128, 0);

constexpr WORD32 MIPS_DBLUE   = makeRgb(0, 0, 128);
constexpr WORD32 MIPS_DMAGENTA= makeRgb(128, 0, 128);
constexpr WORD32 MIPS_DRED    = makeRgb(128, 0, 0);
constexpr WORD32 MIPS_LGREY   = makeRgb(192, 192, 192);

// Graphics terminal is 50x50 pixels, each one eight screen pixels wide.
constexpr int GSXY = 50;
constexpr int GBYTES = GSXY * GSXY;

union DOUBLE64 {
	WORD64 u;
	SIGNED64 s;
	double d;
};

/* pipeline stage status */

constexpr auto NOT_A_BRANCH = 0;
constexpr auto BRANCH_TAKEN = 1;
constexpr auto BRANCH_NOT_TAKEN = 2;

constexpr auto OK = 0;

// stalls...

constexpr auto RAW = 1;
constexpr auto WAW = 2;
constexpr auto STALLED = 3;
constexpr auto HALTED = 4;
constexpr auto STRUCTURAL = 5;
constexpr auto WAR = 6;
constexpr auto BRANCH_TAKEN_STALL = 7;
constexpr auto BRANCH_MISPREDICTED_STALL = 8;

// advisories....

constexpr auto DATA_ERR = 9;
constexpr auto EMPTY = 10;
constexpr auto DIVIDE_BY_ZERO = 11;
constexpr auto INTEGER_OVERFLOW = 12;
constexpr auto NO_SUCH_DATA_MEMORY = 13;
constexpr auto LOADS = 14;
constexpr auto STORES = 15;
constexpr auto NO_SUCH_CODE_MEMORY = 16;
constexpr auto DATA_MISALIGNED = 17;
constexpr auto WAITING_FOR_INPUT = 18;

/* register status */

enum class RegisterSource : SIGNED32
{
	NotAvailable = 0,
	Register = 1,
	Mem = 2,
	Ex = 3,
	Id = 4,
	Add = 5,
	Mul = 6,
	Div = 7
};

constexpr RegisterSource& operator++(RegisterSource& source)
{
	source = static_cast<RegisterSource>(
		static_cast<SIGNED32>(source) + 1);
	return source;
}

constexpr RegisterSource operator++(RegisterSource& source, int)
{
	const RegisterSource previous = source;
	++source;
	return previous;
}

constexpr RegisterSource& operator--(RegisterSource& source)
{
	source = static_cast<RegisterSource>(
		static_cast<SIGNED32>(source) - 1);
	return source;
}

constexpr RegisterSource operator--(RegisterSource& source, int)
{
	const RegisterSource previous = source;
	--source;
	return previous;
}

constexpr bool operator<(const RegisterSource a, const RegisterSource b)
{
	return static_cast<SIGNED32>(a) < static_cast<SIGNED32>(b);
}

constexpr bool operator<=(const RegisterSource a, const RegisterSource b)
{
	return static_cast<SIGNED32>(a) <= static_cast<SIGNED32>(b);
}

constexpr bool operator>(const RegisterSource a, const RegisterSource b)
{
	return static_cast<SIGNED32>(a) > static_cast<SIGNED32>(b);
}

/* significant instruction types */

enum {
	R_TYPE = 1,
	I_TYPE = 2,
	J_TYPE = 3,
	F_TYPE = 4,
	M_TYPE = 5,
	B_TYPE = 6
};

constexpr auto NOP = 0;
constexpr auto LOAD = 1;
constexpr auto STORE = 2;
constexpr auto REG1I = 3;
constexpr auto REG2I = 4;
constexpr auto REG2S = 5;
constexpr auto JUMP = 6;
constexpr auto JREG = 7;
constexpr auto HALT = 8;
constexpr auto REG3F = 9;
constexpr auto BRANCH = 10;
constexpr auto REG3 = 11;
constexpr auto REGID = 12;
constexpr auto FLOAD = 13;
constexpr auto FSTORE = 14;
constexpr auto JREGN = 15;
constexpr auto REG2F = 16;
constexpr auto REG3X = 17;
constexpr auto REGDI = 18;
constexpr auto REG2C = 19;
constexpr auto BC = 20;

constexpr auto I_SPECIAL = 0x00;
constexpr auto I_COP1 = 0x11;
constexpr auto I_DOUBLE = 0x11;
constexpr auto I_MTC1 = 0x04;
constexpr auto I_MFC1 = 0x00;
constexpr auto I_BC = 0x08;
constexpr auto I_HALT = 0x01;

constexpr auto I_J = 0x02;
constexpr auto I_JAL = 0x03;
constexpr auto I_BEQ = 0x04;
constexpr auto I_BNE = 0x05;
constexpr auto I_BEQZ = 0x06;
constexpr auto I_BNEZ = 0x07;

constexpr auto I_DADDI = 0x18;
constexpr auto I_DADDIU = 0x19;
constexpr auto I_SLTI = 0x0A;
constexpr auto I_SLTIU = 0x0B;
constexpr auto I_ANDI = 0x0C;
constexpr auto I_ORI = 0x0D;
constexpr auto I_XORI = 0x0E;
constexpr auto I_LUI = 0x0F;

constexpr auto I_LB = 0x20;
constexpr auto I_LH = 0x21;
constexpr auto I_LW = 0x23;
constexpr auto I_LBU = 0x24;
constexpr auto I_LHU = 0x25;
constexpr auto I_LWU = 0x27;
constexpr auto I_SB = 0x28;
constexpr auto I_SH = 0x29;
constexpr auto I_SW = 0x2B;
constexpr auto I_L_D = 0x35;
constexpr auto I_S_D = 0x3D;
constexpr auto I_LD = 0x37;
constexpr auto I_SD = 0x3F;

constexpr auto R_NOP = 0x00;
constexpr auto R_JR = 0x08;
constexpr auto R_JALR = 0x09;
constexpr auto R_MOVZ = 0x0A;
constexpr auto R_MOVN = 0x0B;

constexpr auto R_DSLLV = 0x14;
constexpr auto R_DSRLV = 0x16;
constexpr auto R_DSRAV = 0x17;
constexpr auto R_DMUL = 0x1C;
constexpr auto R_DMULU = 0x1D;
constexpr auto R_DDIV = 0x1E;
constexpr auto R_DDIVU = 0x1F;

constexpr auto R_AND = 0x24;
constexpr auto R_OR = 0x25;
constexpr auto R_XOR = 0x26;
constexpr auto R_SLT = 0x2A;
constexpr auto R_SLTU = 0x2B;
constexpr auto R_DADD = 0x2C;
constexpr auto R_DADDU = 0x2D;
constexpr auto R_DSUB = 0x2E;
constexpr auto R_DSUBU = 0x2F;

constexpr auto R_DSLL = 0x38;
constexpr auto R_DSRL = 0x3A;
constexpr auto R_DSRA = 0x3B;

constexpr auto F_ADD_D = 0x00;
constexpr auto F_SUB_D = 0x01;
constexpr auto F_MUL_D = 0x02;
constexpr auto F_DIV_D = 0x03;
constexpr auto F_MOV_D = 0x06;
constexpr auto F_CVT_D_L = 0x21;
constexpr auto F_CVT_L_D = 0x25;
constexpr auto F_C_LT_D = 0x3C;
constexpr auto F_C_LE_D = 0x3E;
constexpr auto F_C_EQ_D = 0x32;

struct op_code_info
{
	const char* name;
	BYTE type;
	BYTE subtype;
	WORD32 op_code;
};

constexpr WORD32 SI(const WORD32 x) { return x << 26; }
constexpr WORD32 SR(const WORD32 x) { return x | (I_SPECIAL << 26); }
constexpr WORD32 SF(const WORD32 x) { return x | (I_COP1 << 26) | (I_DOUBLE << 21); }
constexpr auto SMTC1 = (I_COP1 << 26 | I_MTC1 << 21);
constexpr auto SMFC1 = (I_COP1 << 26 | I_MFC1 << 21);
constexpr auto SBC1F = (I_COP1 << 26 | I_BC << 21);
constexpr auto SBC1T = (I_COP1 << 26 | I_BC << 21 | 1 << 16);

constexpr auto CODE = 1;
constexpr auto DATA = 2;

constexpr auto STEP = 8;
constexpr auto MASK = (~static_cast<WORD64>(0));

struct RESULT
{
	int IF;
	int ID;
	int EX;
	int MEM;
	int WB;
	int DIVIDER;
	std::array<int, PipelineStageCount> ADDER;
	std::array<int, PipelineStageCount> MULTIPLIER;
	int idrr;
	int exrr;
	int memrr;
	int addrr;
	int mulrr;
	int divrr;
};

struct symbol_table
{
	std::string symb;
	BYTE type;
	WORD32 value;
};

struct instruction
{
	int type, function, opcode, tf, target;
	int rs, rt, rd;
	int src1, src2;
	SIGNED32 Imm;
};

struct reg
{
	WORD64 val;
	RegisterSource source;
};

struct processor
{
	ProcessorStatus status;
	std::span<BYTE> code;
	std::span<BYTE> cstat;
	std::span<BYTE> data;
	std::span<BYTE> dstat;
	WORD32 PC;
	std::array<reg, RegisterCount> rreg;
	std::array<reg, RegisterCount> wreg;
	bool fp_cc;

	void reset();
};

struct if_id_reg
{
	WORD32 IR;  /* pointer to instruction in memory */
	instruction ins;
	WORD32 NPC;
	bool active;
	bool predicted;
};

struct id_ex_reg
{
	WORD32 IR;
	instruction ins;
	int rA, rB;
	WORD32 NPC;
	WORD64 ALUOutput;
	SIGNED32 Imm;
	bool active;
	int cycles;
};

struct ex_mem_reg
{
	WORD32 IR;
	instruction ins;
	int rB;
	WORD64 ALUOutput;
	WORD32 NPC;
	bool active;
	bool condition;
};

struct mem_wb_reg
{
	WORD32 IR;
	instruction ins;
	WORD64 ALUOutput, LMD;
	WORD32 NPC;
	bool active;
	bool condition;
};

struct pipeline
{
	bool active;
	bool halting;
	bool branch;
	WORD32 destination;
	int ADD_LATENCY;
	int MUL_LATENCY;
	int DIV_LATENCY;

	if_id_reg  if_id;
	id_ex_reg integer;
	std::array<id_ex_reg, PipelineStageCount> m;
	std::array<id_ex_reg, PipelineStageCount> a;
	id_ex_reg div;
	ex_mem_reg ex_mem;
	mem_wb_reg  mem_wb;

	void reset(int addLatency, int mulLatency, int divLatency);
};

struct entry
{
	Stage stage;
	BYTE substage;
	BYTE cause;
};

struct record
{
	WORD32 IR;
	WORD32 start_cycle;
	std::array<entry, HistoryCycleLimit> status;
};

// Helpers for the unaligned little-endian accesses that the original Windows
// code performed with pointer casts.  They keep the simulator valid on
// platforms with strict alignment requirements and avoid strict-aliasing UB.
template <typename T>
inline T loadRaw(const void* ptr)
{
	auto bytes = static_cast<const BYTE*>(ptr);
	T value = 0;
	for (std::size_t i = 0; i < sizeof(T); ++i)
		value |= static_cast<T>(bytes[i]) << (8 * i);
	return value;
}

template <typename T>
inline void storeRaw(void* ptr, T value)
{
	const auto bytes = static_cast<BYTE*>(ptr);
	for (std::size_t i = 0; i < sizeof(T); ++i)
		bytes[i] = static_cast<BYTE>(value >> (8 * i));
}

} // namespace qtmips64
