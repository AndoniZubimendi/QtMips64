// QtMips64 - port portable a Qt6 de WinMIPS64.
#pragma once

#include "types.h"

#include <cctype>
#include <cstring>
#include <string_view>

namespace qtmips64 {

inline constexpr const char* Directives[] =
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

inline constexpr op_code_info InstructionSet[] = {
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
	{"nor",    R_TYPE, InstructionType::Reg3,   SR(R_NOR)},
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

inline const op_code_info* findInstruction(const std::string_view name)
{
	for (const op_code_info* info = InstructionSet; info->name != nullptr; ++info)
	{
		if (name.size() != std::strlen(info->name)) continue;
		bool equal = true;
		for (std::size_t i = 0; i < name.size(); ++i)
		{
			if (std::tolower(static_cast<unsigned char>(name[i])) != info->name[i])
			{
				equal = false;
				break;
			}
		}
		if (equal) return info;
	}
	return nullptr;
}

inline bool isDirective(const std::string_view name)
{
	for (const char* const* directive = Directives; *directive != nullptr; ++directive)
	{
		if (name == *directive) return true;
	}
	return false;
}

} // namespace qtmips64
