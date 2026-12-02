// QtMips64 - port portable a Qt6 de WinMIPS64.
#include "pipeline_internal.h"

#include "types.h"

namespace qtmips64 {

bool is_control_transfer(const InstructionType type)
{
	switch (type)
	{
	case InstructionType::Branch:
	case InstructionType::Bc:
	case InstructionType::Jump:
	case InstructionType::JReg:
	case InstructionType::JRegN:
		return true;
	default:
		return false;
	}
}

InstructionType get_type(const WORD32 instruct)
{
	InstructionType type;
	int function, opcode, op3;
	type = InstructionType::Nop;
	opcode = (instruct >> 26);
	if (opcode == I_SPECIAL)
	{
		function = (instruct & 0x3F);
		type = InstructionType::Reg3;
		if (function == R_DMULU || function == R_DMUL || function == R_DDIV || function == R_DDIVU)
			type = InstructionType::Reg3X;
		if (function == R_DSRL || function == R_DSRA || function == R_DSLL)
			type = InstructionType::Reg2S;
		if (function == R_JR || function == R_JALR)
			type = InstructionType::JReg;
		if (function == R_NOP)
			type = InstructionType::Nop;
		return type;
	}

	if (opcode == I_COP1)
	{
		int fmt;
		fmt = (instruct >> 21) & 0x1F;
		function = (instruct & 0x3F);
		if (fmt == I_DOUBLE)
		{
			type = InstructionType::Reg3F;
			if (function == F_CVT_L_D || function == F_CVT_D_L || function == F_MOV_D)
				type = InstructionType::Reg2F;
			if (function == F_C_LT_D || function == F_C_LE_D || function == F_C_EQ_D)
				type = InstructionType::Reg2C;
		}
		if (fmt == I_MTC1) type = InstructionType::RegId;
		if (fmt == I_MFC1) type = InstructionType::RegDI;
		if (fmt == I_BC)   type = InstructionType::Bc;
		return type;
	}

	type = InstructionType::Reg2I;
	if (opcode == I_J || opcode == I_JAL) type = InstructionType::Jump;
	if (opcode == I_LUI) type = InstructionType::Reg1I;
	op3 = opcode >> 3;
	if (op3 == 0x4 || opcode == I_LD) type = InstructionType::Load;
	if (op3 == 0x5 || opcode == I_SD) type = InstructionType::Store;
	if (opcode == I_L_D) type = InstructionType::FLoad;
	if (opcode == I_S_D) type = InstructionType::FStore;
	if (opcode == I_BEQ || opcode == I_BNE) type = InstructionType::Branch;
	if (opcode == I_BEQZ || opcode == I_BNEZ) type = InstructionType::JRegN;
	if (opcode == I_HALT) type = InstructionType::Halt;

	return type;
}

InstructionType parse(const WORD32 instruct, instruction* ins)
{ // decode the instruction
	SIGNED32 extend;
	InstructionType type;
	int r1, r2, r3, r4;

	type = get_type(instruct);

	ins->opcode = (instruct >> 26);
	ins->type = type;
	ins->function = (instruct & 0x3F);

	r1 = (instruct >> 16) & 0x1F;
	r2 = (instruct >> 21) & 0x1F;
	r3 = (instruct >> 11) & 0x1F;
	r4 = (instruct >> 6) & 0x1F;

	// identify the target register of this instruction (if any)

	ins->target = -1;
	ins->src1 = -1;   // source register 1
	ins->src2 = -1;   // source register 2
	ins->tf = (instruct >> 16) & 0x01;

	extend = (instruct & 0xFFFF);                /* sign extended */
	ins->Imm = ((extend << 16) >> 16);

	switch (type)
	{
	case InstructionType::Reg3:
	case InstructionType::Reg3X:
		ins->rt = ins->src1 = r1;
		ins->rs = ins->src2 = r2;
		ins->rd = r3;
		ins->target = r3;
		break;

	case InstructionType::Reg2I:
		ins->rt = r1;
		ins->rs = ins->src2 = r2;
		ins->rd = -1;
		ins->target = r1;
		break;

	case InstructionType::Reg1I:
		ins->rt = r1;
		ins->rs = -1;
		ins->rd = -1;
		ins->target = r1;
		break;

	case InstructionType::Load:
		ins->rt = r1;
		ins->rs = ins->src2 = r2;
		ins->rd = -1;
		ins->target = r1;
		break;

	case InstructionType::Store:
		ins->rt = ins->src1 = r1;
		ins->rs = ins->src2 = r2;
		ins->rd = -1;
		break;

	case InstructionType::FStore:
		ins->rs = ins->src1 = r2;
		ins->rt = ins->src2 = r1 + 32;
		ins->rd = -1;   // no rd
		break;

	case InstructionType::FLoad:
		ins->rs = ins->src2 = r2;
		ins->rt = r1 + 32;
		ins->rd = -1;  // no rd
		ins->target = ins->rt;
		break;

	case InstructionType::Reg3F:
		ins->rs = ins->src1 = r3 + 32;
		ins->rd = r4 + 32;
		ins->rt = ins->src2 = r1 + 32;
		ins->target = ins->rd;
		break;

	case InstructionType::Reg2F:
		ins->rs = ins->src1 = r3 + 32;
		ins->rt = -1;    // no rt
		ins->rd = r4 + 32;
		ins->target = ins->rd;
		break;

	case InstructionType::Reg2C:
		ins->rs = ins->src1 = r3 + 32;
		ins->rt = ins->src2 = r1 + 32;
		ins->rd = -1;   // no rd
		break;

	case InstructionType::RegId:
		ins->rs = -1;  // no rs
		ins->rt = ins->src1 = r1;
		ins->rd = r3 + 32;
		ins->target = ins->rd;
		break;

	case InstructionType::RegDI:
		ins->rs = -1; // no rs
		ins->rt = r1;
		ins->rd = ins->src1 = r3 + 32;
		ins->target = ins->rt;
		break;

	case InstructionType::Jump:
		ins->rt = -1;
		ins->rs = -1;
		ins->rd = -1;
		extend = (instruct & 0x3FFFFFF);
		ins->Imm = ((extend << 6) >> 6);
		if (ins->opcode == I_JAL) ins->target = 31;
		break;

	case InstructionType::JReg:
		ins->rt = ins->src1 = r1;
		ins->rs = -1;
		ins->rd = -1;
		if (ins->opcode == I_SPECIAL && ins->function == R_JALR) ins->target = 31;
		break;

	case InstructionType::Reg2S:
		ins->rt = -1;
		ins->rs = ins->src2 = r2;
		ins->rd = r3;
		ins->target = r3;
		ins->Imm = (instruct >> 6) & 0x1F;
		break;

	case InstructionType::JRegN:
		ins->rt = ins->src1 = r1;
		ins->rs = -1;
		ins->rd = -1;
		break;

	case InstructionType::Branch:
		ins->rt = ins->src1 = r1;
		ins->rs = ins->src2 = r2;
		ins->rd = -1;
		break;

	case InstructionType::Halt:
	case InstructionType::Nop:
	case InstructionType::Bc:
	default:
		ins->rt = -1;
		ins->rs = -1;
		ins->rd = -1;
		break;
	}
	return type;
}

bool available(const processor* cpu, const int r)
{
	if (r == 0) return true;
	if (cpu->rreg[r].source <= RegisterSource::NotAvailable) return false;
	return true;
}

void unavail(processor* cpu, const int type, const int r)
{
	if (type == READ || type == BOTH)
	{
		if (cpu->rreg[r].source > RegisterSource::NotAvailable) cpu->rreg[r].source = RegisterSource::NotAvailable;
		else
			cpu->rreg[r].source--;  // even less available!
	}
	if (type == WRITE || type == BOTH)
	{
		if (cpu->wreg[r].source > RegisterSource::NotAvailable) cpu->wreg[r].source = RegisterSource::NotAvailable;
		else
			cpu->wreg[r].source--;
	}
}

void make_available(processor* cpu, const int r, const WORD64 lmd)
{
	if (cpu->rreg[r].source < RegisterSource::NotAvailable)
		cpu->rreg[r].source++;
	else
	{
		cpu->rreg[r].source = RegisterSource::Register;
		cpu->rreg[r].val = lmd;
	}

	if (cpu->wreg[r].source < RegisterSource::NotAvailable)
		cpu->wreg[r].source++;
	else
	{
		cpu->wreg[r].source = RegisterSource::Register;
		cpu->wreg[r].val = lmd;
	}

}

/*
   check for WAW condition
   Check if the destination register r is going to be written
   by one of the FP units.... it may be necessary to stall
*/

bool waw(const pipeline* pipe, const InstructionType type, const int function, const int r)
{
	int i;
	switch (type)
	{
		// any instruction which writes to a register...
	case InstructionType::RegId:
	case InstructionType::RegDI:
	case InstructionType::Load:
	case InstructionType::FLoad:
	case InstructionType::FStore:
	case InstructionType::Store:
	case InstructionType::Reg2F:
	case InstructionType::Reg3:
	case InstructionType::Reg1I:
	case InstructionType::Reg2I:
	case InstructionType::Reg2S:
		if (pipe->div.active && pipe->div.cycles < pipe->DIV_LATENCY && pipe->div.ins.rd == r) return true;
		for (i = 1; i < pipe->MUL_LATENCY; i++)
			if (pipe->m[i].active && pipe->m[i].ins.rd == r) return true;
		for (i = 1; i < pipe->ADD_LATENCY; i++)
			if (pipe->a[i].active && pipe->a[i].ins.rd == r) return true;
		break;

	case InstructionType::Reg3F:
	case InstructionType::Reg3X:
		switch (function)
		{
		case F_DIV_D:
		case R_DDIV:
		case R_DDIVU:
			break;        /* a divide isn't going to pass out anything... */
		case F_MUL_D:
		case R_DMUL:
		case R_DMULU:
			if (pipe->div.active && pipe->div.cycles < pipe->DIV_LATENCY && pipe->div.ins.rd == r) return true;
			for (i = 1; i < pipe->ADD_LATENCY; i++)
				if (pipe->a[i].active && pipe->a[i].ins.rd == r) return true;
			break;
		case F_ADD_D:
		case F_SUB_D:
			if (pipe->div.active && pipe->div.cycles < pipe->DIV_LATENCY && pipe->div.ins.rd == r) return true;
			for (i = 1; i < pipe->MUL_LATENCY; i++)
				if (pipe->m[i].active && pipe->m[i].ins.rd == r) return true;
			break;
		default:
			break;
		}
		break;
	default:
		break;
	}

	return false;
}


bool already_target(const pipeline* pipe, const int reg)
{
	if (pipe->div.active && pipe->div.cycles == pipe->DIV_LATENCY && pipe->div.ins.rd == reg)
		return true;
	if (pipe->m[0].active && pipe->m[0].ins.rd == reg)
		return true;
	if (pipe->a[0].active && pipe->a[0].ins.rd == reg)
		return true;

	// check if there is an integer instruction in EX targetting reg

	if (pipe->integer.active && pipe->integer.ins.target == reg)
		return true;

	return false;
}

bool already_waitedfor(const pipeline* pipe, const int reg)
{
	if (pipe->m[0].active)
	{
		if (pipe->m[0].ins.rs == reg || pipe->m[0].ins.rt == reg) return true;
	}
	if (pipe->a[0].active)
	{
		if (pipe->a[0].ins.rs == reg || pipe->a[0].ins.rt == reg) return true;
	}
	if (pipe->div.active && pipe->div.cycles == pipe->DIV_LATENCY)
	{
		if (pipe->div.ins.rs == reg || pipe->div.ins.rt == reg) return true;
	}
	/* V1.53 */
	if (pipe->integer.active)
	{
		if (pipe->integer.ins.src1 == reg || pipe->integer.ins.src2 == reg) return true;
	}
	return false;
}


} // namespace qtmips64
