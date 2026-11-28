// Adapted from WinMIPS64's original pipeline.cpp for the QtMips64 port.
// The algorithm is the original one; only the platform types/accessors changed.

/*
   MIPS 64 Pipeline Simulator, a la Hennesy & Patterson

   Stages are executed in reverse order - WB/MEM/EX/ID/IF
   In effect instructions are "dragged" through the pipeline
   from the back.

   However this causes problems that need to be addressed, as each stage should
   really be executed simultaneously, taking care to do appropriate things
   on both the Leading and Trailing clock edges.

   Forwarding is handled by maintaining two sets of registers
   the Read Registers and the Write Registers. Register status
   is also recorded, indicating where the latest register value is available,
   from, i.e. from the register itself, or forwarded from one of the various
   pipeline registers. If a register is not available - from anywhere - we
   get a stall.

   If forwarding is disabled, the instruction is stalled in ID.

   If forwarding is enabled the instruction is allowed to progress until
   stalled by the unavailibility of a register.

   At each pipeline stage Register values are read from the Read register,
   (indicating its status after the last clock tick) and updated to the Write
   register. However..

   1. As WB takes place on the leading edge, it updates both Read and Write
	  Registers
   2. A forwarded value must be nullified once a newer value becomes
	  available, so if EX is writing to a register, both its Read and Write
	  Status are updated so that earlier stages are immediately notified.

   At the end of a clock-tick the write registers are copied into the Read
   registers.

   Note that only the most recently available value for a register is
   stored. So a register display should only be updated if a register
   has the availability status FROM_REGISTER.

   Copyright (c) Mike Scott 2003
*/

#include "pipeline_engine.h"
#include "types.h"
#include "utils.h"

namespace qtmips64 {

/* get instruction type */

constexpr auto MMIO = 0x10000;

static int get_type(WORD32 instruct)
{
	int type, fmt, function, opcode, op3;
	type = 0;
	opcode = (instruct >> 26);
	if (opcode == I_SPECIAL)
	{
		function = (instruct & 0x3F);
		type = REG3;
		if (function == R_DMULU || function == R_DMUL || function == R_DDIV || function == R_DDIVU)
			type = REG3X;
		if (function == R_DSRL || function == R_DSRA || function == R_DSLL)
			type = REG2S;
		if (function == R_JR || function == R_JALR)
			type = JREG;
		if (function == R_NOP)
			type = NOP;
		return type;
	}

	if (opcode == I_COP1)
	{
		fmt = (instruct >> 21) & 0x1F;
		function = (instruct & 0x3F);
		if (fmt == I_DOUBLE)
		{
			type = REG3F;
			if (function == F_CVT_L_D || function == F_CVT_D_L || function == F_MOV_D)
				type = REG2F;
			if (function == F_C_LT_D || function == F_C_LE_D || function == F_C_EQ_D)
				type = REG2C;
		}
		if (fmt == I_MTC1) type = REGID;
		if (fmt == I_MFC1) type = REGDI;
		if (fmt == I_BC)   type = BC;
		return type;
	}

	type = REG2I;
	if (opcode == I_J || opcode == I_JAL) type = JUMP;
	if (opcode == I_LUI) type = REG1I;
	op3 = opcode >> 3;
	if (op3 == 0x4 || opcode == I_LD) type = LOAD;
	if (op3 == 0x5 || opcode == I_SD) type = STORE;
	if (opcode == I_L_D) type = FLOAD;
	if (opcode == I_S_D) type = FSTORE;
	if (opcode == I_BEQ || opcode == I_BNE) type = BRANCH;
	if (opcode == I_BEQZ || opcode == I_BNEZ) type = JREGN;
	if (opcode == I_HALT) type = HALT;

	return type;
}

static int parse(WORD32 instruct, instruction* ins)
{ // decode the instruction
	SIGNED32 extend;
	int type, r1, r2, r3, r4;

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
	case REG3:
	case REG3X:
		ins->rt = ins->src1 = r1;
		ins->rs = ins->src2 = r2;
		ins->rd = r3;
		ins->target = r3;
		break;

	case REG2I:
		ins->rt = r1;
		ins->rs = ins->src2 = r2;
		ins->rd = -1;
		ins->target = r1;
		break;

	case REG1I:
		ins->rt = r1;
		ins->rs = -1;
		ins->rd = -1;
		ins->target = r1;
		break;

	case LOAD:
		ins->rt = r1;
		ins->rs = ins->src2 = r2;
		ins->rd = -1;
		ins->target = r1;
		break;

	case STORE:
		ins->rt = ins->src1 = r1;
		ins->rs = ins->src2 = r2;
		ins->rd = -1;
		break;

	case FSTORE:
		ins->rs = ins->src1 = r2;
		ins->rt = ins->src2 = r1 + 32;
		ins->rd = -1;   // no rd
		break;

	case FLOAD:
		ins->rs = ins->src2 = r2;
		ins->rt = r1 + 32;
		ins->rd = -1;  // no rd
		ins->target = ins->rt;
		break;

	case REG3F:
		ins->rs = ins->src1 = r3 + 32;
		ins->rd = r4 + 32;
		ins->rt = ins->src2 = r1 + 32;
		ins->target = ins->rd;
		break;

	case REG2F:
		ins->rs = ins->src1 = r3 + 32;
		ins->rt = -1;    // no rt
		ins->rd = r4 + 32;
		ins->target = ins->rd;
		break;

	case REG2C:
		ins->rs = ins->src1 = r3 + 32;
		ins->rt = ins->src2 = r1 + 32;
		ins->rd = -1;   // no rd
		break;

	case REGID:
		ins->rs = -1;  // no rs
		ins->rt = ins->src1 = r1;
		ins->rd = r3 + 32;
		ins->target = ins->rd;
		break;

	case REGDI:
		ins->rs = -1; // no rs
		ins->rt = r1;
		ins->rd = ins->src1 = r3 + 32;
		ins->target = ins->rt;
		break;

	case JUMP:
		ins->rt = -1;
		ins->rs = -1;
		ins->rd = -1;
		extend = (instruct & 0x3FFFFFF);
		ins->Imm = ((extend << 6) >> 6);
		if (ins->opcode == I_JAL) ins->target = 31;
		break;

	case JREG:
		ins->rt = ins->src1 = r1;
		ins->rs = -1;
		ins->rd = -1;
		if (ins->opcode == I_SPECIAL && ins->function == R_JALR) ins->target = 31;
		break;

	case REG2S:
		ins->rt = -1;
		ins->rs = ins->src2 = r2;
		ins->rd = r3;
		ins->target = r3;
		ins->Imm = (instruct >> 6) & 0x1F;
		break;

	case JREGN:
		ins->rt = ins->src1 = r1;
		ins->rs = -1;
		ins->rd = -1;
		break;

	case BRANCH:
		ins->rt = ins->src1 = r1;
		ins->rs = ins->src2 = r2;
		ins->rd = -1;
		break;

	case HALT:
	case NOP:
	case BC:
	default:
		ins->rt = -1;
		ins->rs = -1;
		ins->rd = -1;
		break;
	}
	return type;
}

static BOOL available(processor* cpu, int r)
{
	if (r == 0) return TRUE;
	if (cpu->rreg[r].source <= NOT_AVAILABLE) return FALSE;
	return TRUE;
}

static void unavail(processor* cpu, int type, int r)
{
	if (type == READ || type == BOTH)
	{
		if (cpu->rreg[r].source > NOT_AVAILABLE) cpu->rreg[r].source = NOT_AVAILABLE;
		else
			cpu->rreg[r].source--;  // even less available!
	}
	if (type == WRITE || type == BOTH)
	{
		if (cpu->wreg[r].source > NOT_AVAILABLE) cpu->wreg[r].source = NOT_AVAILABLE;
		else
			cpu->wreg[r].source--;
	}
}

static void make_available(processor* cpu, int r, WORD64 lmd)
{
	if (cpu->rreg[r].source < NOT_AVAILABLE)
		cpu->rreg[r].source++;
	else
	{
		cpu->rreg[r].source = FROM_REGISTER;
		cpu->rreg[r].val = lmd;
	}

	if (cpu->wreg[r].source < NOT_AVAILABLE)
		cpu->wreg[r].source++;
	else
	{
		cpu->wreg[r].source = FROM_REGISTER;
		cpu->wreg[r].val = lmd;
	}

}

/*
   check for WAW condition
   Check if the destination register r is going to be written
   by one of the FP units.... it may be necessary to stall
*/

static BOOL waw(pipeline* pipe, int type, int function, int r)
{
	int i;
	switch (type)
	{
		// any instruction which writes to a register...
	case REGID:
	case REGDI:
	case LOAD:
	case FLOAD:
	case FSTORE:
	case STORE:
	case REG2F:
	case REG3:
	case REG1I:
	case REG2I:
	case REG2S:
		if (pipe->div.active && pipe->div.cycles < pipe->DIV_LATENCY && pipe->div.ins.rd == r) return TRUE;
		for (i = 1; i < pipe->MUL_LATENCY; i++)
			if (pipe->m[i].active && pipe->m[i].ins.rd == r) return TRUE;
		for (i = 1; i < pipe->ADD_LATENCY; i++)
			if (pipe->a[i].active && pipe->a[i].ins.rd == r) return TRUE;
		break;

	case REG3F:
	case REG3X:
		switch (function)
		{
		case F_DIV_D:
		case R_DDIV:
		case R_DDIVU:
			break;        /* a divide isn't going to pass out anything... */
		case F_MUL_D:
		case R_DMUL:
		case R_DMULU:
			if (pipe->div.active && pipe->div.cycles < pipe->DIV_LATENCY && pipe->div.ins.rd == r) return TRUE;
			for (i = 1; i < pipe->ADD_LATENCY; i++)
				if (pipe->a[i].active && pipe->a[i].ins.rd == r) return TRUE;
			break;
		case F_ADD_D:
		case F_SUB_D:
			if (pipe->div.active && pipe->div.cycles < pipe->DIV_LATENCY && pipe->div.ins.rd == r) return TRUE;
			for (i = 1; i < pipe->MUL_LATENCY; i++)
				if (pipe->m[i].active && pipe->m[i].ins.rd == r) return TRUE;
			break;
		default:
			break;
		}
		break;
	default:
		break;
	}

	return FALSE;
}

int PipelineEngine::if_stage()
{
	int status;
	instruction ins;
	WORD32 codeword;

	/* instruction fetch */

	if (pipe_.if_id.active) return STALLED;
	/*
		if (!cpu_.cstat.empty())
			if (cpu_.cstat[cpu_.PC])
			{
		 //       cpu_.cstat[cpu_.PC]=0; // Clear Break-point
				return BREAK;          // Break

			}
	*/
	if (pipe_.active)
	{
		pipe_.if_id.IR = cpu_.PC;
		codeword = loadRaw<WORD32>(&cpu_.code[cpu_.PC]);
		parse(codeword, &ins);
	}
	else
	{ /* if pipeline is inactive, deactivate the pipe */
		pipe_.if_id.active = FALSE;
		return OK;
	}

	pipe_.if_id.ins = ins;


	/* Instruction just fetched may need to be nullified */

	pipe_.if_id.active = TRUE;
	if (!config_.delay_slot && pipe_.branch)
	{
		pipe_.if_id.active = FALSE;
		pipe_.if_id.ins.type = NOP;
	}

	if (pipe_.if_id.ins.type == HALT) pipe_.active = FALSE;

	/* check for branches */

	pipe_.if_id.NPC = cpu_.PC + 4;
	pipe_.if_id.predicted = FALSE;

	if (!pipe_.branch && config_.branch_target_buffer && (cpu_.cstat[cpu_.PC] & 2))
	{ // predict branch taken
		pipe_.if_id.NPC = cpu_.PC + 4 + 4 * ins.Imm;
		pipe_.if_id.predicted = TRUE;

	}
	else
	{
		if (pipe_.branch && pipe_.active) pipe_.if_id.NPC = pipe_.destination;
	}
	status = OK;
	if (pipe_.if_id.NPC >= cpu_.codesize)
	{
		status = NO_SUCH_CODE_MEMORY;
		pipe_.active = FALSE;
		//		pipe_.halting=TRUE;
	}
	else cpu_.PC = pipe_.if_id.NPC;

	pipe_.branch = FALSE;

	return status;
}

static BOOL already_target(pipeline* pipe, int reg)
{
	if (pipe->div.active && pipe->div.cycles == pipe->DIV_LATENCY && pipe->div.ins.rd == reg)
		return TRUE;
	if (pipe->m[0].active && pipe->m[0].ins.rd == reg)
		return TRUE;
	if (pipe->a[0].active && pipe->a[0].ins.rd == reg)
		return TRUE;

	// check if there is an integer instruction in EX targetting reg

	if (pipe->integer.active && pipe->integer.ins.target == reg)
		return TRUE;

	return FALSE;
}

static BOOL already_waitedfor(pipeline* pipe, int reg)
{
	if (pipe->m[0].active)
	{
		if (pipe->m[0].ins.rs == reg || pipe->m[0].ins.rt == reg) return TRUE;
	}
	if (pipe->a[0].active)
	{
		if (pipe->a[0].ins.rs == reg || pipe->a[0].ins.rt == reg) return TRUE;
	}
	if (pipe->div.active && pipe->div.cycles == pipe->DIV_LATENCY)
	{
		if (pipe->div.ins.rs == reg || pipe->div.ins.rt == reg) return TRUE;
	}
	/* V1.53 */
	if (pipe->integer.active)
	{
		if (pipe->integer.ins.src1 == reg || pipe->integer.ins.src2 == reg) return TRUE;
	}
	return FALSE;
}

int PipelineEngine::id_stage(int* rawreg)
{
	int status, type, branch_status;
	instruction ins;
	BOOL predictable;
	WORD64 A = 0;
	WORD64 B = 0;
	BOOL branch_complete;

	if (!pipe_.if_id.active) return EMPTY;      /* nothing to do   */

	ins = pipe_.if_id.ins;
	type = ins.type;


	if (pipe_.integer.active)
	{

		if (type != REG3F && type != REG3X)  return STALLED; /* exit is blocked */
		/* get A and B registers as required */
			//	else
			//	{
		/* Stall in ID on WAR hazard V1.53 Fix */
			//		if (config_.forwarding && (pipe_.integer.rA==ins.rd || pipe_.integer.rB==ins.rd))
			//		{
			//			*rawreg=ins.rd;
			//			return WAR;
			//		}
			//	}
	}

	switch (type)
	{
	case LOAD:
	case FLOAD:
	case REG2I:
	case REG2S:
	case REG2F:
		if (!config_.forwarding)
		{ // Stall it in ID - must wait for reg to be Written Back
			if (!available(&cpu_, ins.rs)) { *rawreg = ins.rs; return RAW; }
		}
		pipe_.integer.rA = ins.rs;
		pipe_.integer.rB = -1;
		break;

	case REGID:
		if (!config_.forwarding)
		{ // Stall it in ID - must wait for reg to be Written Back
			if (!available(&cpu_, ins.rt)) { *rawreg = ins.rt; return RAW; }
		}
		pipe_.integer.rA = ins.rt;
		pipe_.integer.rB = -1;
		break;

	case REGDI:
		if (!config_.forwarding)
		{ // Stall it in ID - must wait for reg to be Written Back
			if (!available(&cpu_, ins.rd)) { *rawreg = ins.rd; return RAW; }
		}
		pipe_.integer.rA = ins.rd;
		pipe_.integer.rB = -1;
		break;


	case STORE:
	case REG3:
	case FSTORE:
	case REG2C:
		if (!config_.forwarding)
		{
			if (!available(&cpu_, ins.rt)) { *rawreg = ins.rt; return RAW; }
			if (!available(&cpu_, ins.rs)) { *rawreg = ins.rs; return RAW; }
		}
		pipe_.integer.rA = ins.rs;
		pipe_.integer.rB = ins.rt;
		break;

	case REG3F:
	case REG3X:
		if (!config_.forwarding)
		{
			if (!available(&cpu_, ins.rt)) { *rawreg = ins.rt; return RAW; }
			if (!available(&cpu_, ins.rs)) { *rawreg = ins.rs; return RAW; }
		}
		break;
	case JREG:
	case JREGN:
		if (!available(&cpu_, ins.rt)) { *rawreg = ins.rt; return RAW; }
		B = cpu_.rreg[ins.rt].val;
		break;
	case BRANCH:
		if (!available(&cpu_, ins.rs)) { *rawreg = ins.rs; return RAW; }
		if (!available(&cpu_, ins.rt)) { *rawreg = ins.rt; return RAW; }
		A = cpu_.rreg[ins.rs].val;
		B = cpu_.rreg[ins.rt].val;
		break;
	default:
		break;
	}

	/* jumps and branches (and FPs) */
	branch_complete = FALSE;
	branch_status = NOT_A_BRANCH;
	predictable = FALSE;
	/*
	   Lots of good reasons for holding an instruction back in ID
	   For example output register is waiting to be read by instruction in front -
	   must not overtake it!
	   Any of the registers are waiting for pipeline completions!
	*/

	switch (type)
	{
	case REG2F:
	case REG2S:
		if (already_target(&pipe_, ins.rs)) { *rawreg = ins.rs; return RAW; }
		if (already_target(&pipe_, ins.rd)) { *rawreg = ins.rd; return WAW; }
		if (already_waitedfor(&pipe_, ins.rd)) { *rawreg = ins.rd; return WAR; } // new
		break;
	case REG2C:
	case STORE:
	case FSTORE:
		if (already_target(&pipe_, ins.rs)) { *rawreg = ins.rs; return RAW; }
		if (already_target(&pipe_, ins.rt)) { *rawreg = ins.rt; return RAW; }
		break;
	case REG2I:
	case LOAD:
	case FLOAD:
		if (already_target(&pipe_, ins.rs)) { *rawreg = ins.rs; return RAW; }
		if (already_target(&pipe_, ins.rt)) { *rawreg = ins.rt; return RAW; }
		if (already_waitedfor(&pipe_, ins.rt)) { *rawreg = ins.rt; return WAR; }
		break;
	case REG1I:
		if (already_target(&pipe_, ins.rt)) { *rawreg = ins.rt; return RAW; }
		if (already_waitedfor(&pipe_, ins.rt)) { *rawreg = ins.rt; return WAR; }
		break;
	case REG3:
		if (already_target(&pipe_, ins.rs)) { *rawreg = ins.rs; return RAW; }
		if (already_target(&pipe_, ins.rt)) { *rawreg = ins.rt; return RAW; }
		if (already_target(&pipe_, ins.rd)) { *rawreg = ins.rd; return WAW; }
		if (already_waitedfor(&pipe_, ins.rd)) { *rawreg = ins.rd; return WAR; }
		break;
	case REGDI:
	case REGID:
		if (already_target(&pipe_, ins.rt)) { *rawreg = ins.rt; return RAW; }
		if (already_target(&pipe_, ins.rd)) { *rawreg = ins.rd; return WAW; }
		if (already_waitedfor(&pipe_, ins.rd)) { *rawreg = ins.rd; return WAR; }
		break;
	case REG3F:
	case REG3X:
		switch (ins.function)
		{
		case F_ADD_D:
		case F_SUB_D:
			if (pipe_.a[0].active) return STALLED;
			if (already_target(&pipe_, ins.rs)) { *rawreg = ins.rs; return RAW; }
			if (already_target(&pipe_, ins.rt)) { *rawreg = ins.rt; return RAW; }
			if (already_target(&pipe_, ins.rd)) { *rawreg = ins.rd; return WAW; }
			if (already_waitedfor(&pipe_, ins.rd)) { *rawreg = ins.rd; return WAR; }
			pipe_.a[0].rA = ins.rs;
			pipe_.a[0].rB = ins.rt;
			pipe_.a[0].active = TRUE;
			pipe_.a[0].NPC = pipe_.if_id.NPC;
			pipe_.a[0].IR = pipe_.if_id.IR;
			pipe_.a[0].ins = ins;
			break;
		case F_MUL_D:
		case R_DMUL:
		case R_DMULU:
			//char txt[80];
			//sprintf(txt,"need ins.rs= %d and ins.rt= %d",ins.rs,ins.rt);
			//AfxMessageBox(txt);
			if (pipe_.m[0].active) return STALLED;
			if (already_target(&pipe_, ins.rs)) { *rawreg = ins.rs; return RAW; }
			if (already_target(&pipe_, ins.rt)) { *rawreg = ins.rt; return RAW; }
			if (already_target(&pipe_, ins.rd)) { *rawreg = ins.rd; return WAW; }
			if (already_waitedfor(&pipe_, ins.rd)) { *rawreg = ins.rd; return WAR; }
			pipe_.m[0].rA = ins.rs;
			pipe_.m[0].rB = ins.rt;
			pipe_.m[0].active = TRUE;
			pipe_.m[0].NPC = pipe_.if_id.NPC;
			pipe_.m[0].IR = pipe_.if_id.IR;
			pipe_.m[0].ins = ins;
			//	unavail(&cpu_,BOTH,ins.rd);
			break;
		case F_DIV_D:
		case R_DDIV:
		case R_DDIVU:
			if (pipe_.div.active) return STALLED;
			if (already_target(&pipe_, ins.rs)) { *rawreg = ins.rs; return RAW; }
			if (already_target(&pipe_, ins.rt)) { *rawreg = ins.rt; return RAW; }
			if (already_target(&pipe_, ins.rd)) { *rawreg = ins.rd; return WAW; }
			if (already_waitedfor(&pipe_, ins.rd)) { *rawreg = ins.rd; return WAR; }
			pipe_.div.rA = ins.rs;
			pipe_.div.rB = ins.rt;
			pipe_.div.active = TRUE;
			pipe_.div.NPC = pipe_.if_id.NPC;
			pipe_.div.IR = pipe_.if_id.IR;
			pipe_.div.ins = ins;
			pipe_.div.cycles = pipe_.DIV_LATENCY;
			break;
		default:
			break;
		}
		pipe_.if_id.active = FALSE;
		return OK;
	case BRANCH:
		if (already_target(&pipe_, ins.rs)) { *rawreg = ins.rs; return RAW; }
		if (already_target(&pipe_, ins.rt)) { *rawreg = ins.rt; return RAW; }

		branch_complete = TRUE;
		branch_status = BRANCH_NOT_TAKEN;
		predictable = TRUE;
		if (ins.opcode == I_BEQ && (A == B))
		{
			branch_status = BRANCH_TAKEN;
			pipe_.branch = TRUE;
			pipe_.destination = pipe_.if_id.NPC + 4 * pipe_.if_id.ins.Imm;
		}
		if (ins.opcode == I_BNE && (A != B))
		{
			branch_status = BRANCH_TAKEN;
			pipe_.branch = TRUE;
			pipe_.destination = pipe_.if_id.NPC + 4 * pipe_.if_id.ins.Imm;
		}
		pipe_.if_id.active = FALSE;
		break;

	case BC:
		branch_complete = TRUE;
		branch_status = BRANCH_NOT_TAKEN;
		predictable = TRUE;
		if (ins.tf && cpu_.fp_cc)
		{
			branch_status = BRANCH_TAKEN;
			pipe_.branch = TRUE;
			pipe_.destination = pipe_.if_id.NPC + 4 * pipe_.if_id.ins.Imm;
		}
		if (!ins.tf && !cpu_.fp_cc)
		{
			branch_status = BRANCH_TAKEN;
			pipe_.branch = TRUE;
			pipe_.destination = pipe_.if_id.NPC + 4 * pipe_.if_id.ins.Imm;
		}
		pipe_.if_id.active = FALSE;
		break;

	case JREGN:
		if (already_target(&pipe_, ins.rt)) { *rawreg = ins.rt; return RAW; }

		branch_complete = TRUE;
		branch_status = BRANCH_NOT_TAKEN;
		predictable = TRUE;
		if (B == 0 && ins.opcode == I_BEQZ)
		{
			branch_status = BRANCH_TAKEN;
			pipe_.branch = TRUE;
			pipe_.destination = pipe_.if_id.NPC + 4 * pipe_.if_id.ins.Imm;
		}
		if (B != 0 && ins.opcode == I_BNEZ)
		{
			branch_status = BRANCH_TAKEN;
			pipe_.branch = TRUE;
			pipe_.destination = pipe_.if_id.NPC + 4 * pipe_.if_id.ins.Imm;
		}
		pipe_.if_id.active = FALSE;
		break;
	case JUMP:
		predictable = TRUE;
		branch_status = BRANCH_TAKEN;
		if (ins.opcode == I_J)
		{
			branch_complete = TRUE;
			pipe_.branch = TRUE;
			pipe_.destination = pipe_.if_id.NPC + 4 * pipe_.if_id.ins.Imm;
			pipe_.if_id.active = FALSE;
		}
		if (ins.opcode == I_JAL)
		{
			pipe_.branch = TRUE;
			pipe_.destination = pipe_.if_id.NPC + 4 * pipe_.if_id.ins.Imm;
			//     if (config_.forwarding)
			//     {
			//         cpu_.wreg[31].val=pipe_.if_id.NPC;
			//         cpu_.wreg[31].source=FROM_ID;
			//     }
			//     else
		 //			unavail(&cpu_,WRITE,31);
		}
		break;
	case JREG:
		if (already_target(&pipe_, ins.rt)) { *rawreg = ins.rt; return RAW; }

		branch_status = BRANCH_TAKEN;
		if (ins.opcode == I_SPECIAL && ins.function == R_JR)
		{
			branch_complete = TRUE;
			pipe_.branch = TRUE;
			pipe_.destination = static_cast<WORD32>(B);
			pipe_.if_id.active = FALSE;
		}
		//    break;
		if (ins.opcode == I_SPECIAL && ins.function == R_JALR)
		{
			pipe_.branch = TRUE;
			pipe_.destination = static_cast<WORD32>(B);
			//    if (config_.forwarding)
			//    {
			//        cpu_.wreg[31].val=pipe_.if_id.NPC;
			//        cpu_.wreg[31].source=FROM_ID;
			//    }
			//    else
			//		unavail(&cpu_,WRITE,31);
		}
		break;
	default:
		break;
	}

	// indicate branch taken from this address
	// but only if branch target buffer is enabled.

	status = OK;

	if (config_.branch_target_buffer && predictable && !pipe_.if_id.active)
	{
		if (branch_status == BRANCH_TAKEN)
		{
			status = BRANCH_TAKEN_STALL;
			if ((cpu_.cstat[pipe_.if_id.IR] & 2) == 0)
			{ // throw in an extra stall...
				cpu_.cstat[pipe_.if_id.IR] |= 2;
				pipe_.if_id.active = TRUE;
				return status;
			}
			if (pipe_.if_id.predicted)
			{
				pipe_.branch = FALSE;
				status = OK;
			}
		}
		if (branch_status == BRANCH_NOT_TAKEN)
		{
			if (pipe_.if_id.predicted)
			{ // its was predicted, but it didn't happen!
				status = BRANCH_MISPREDICTED_STALL;
				if (cpu_.cstat[pipe_.if_id.IR] & 2)
				{
					cpu_.cstat[pipe_.if_id.IR] &= 0xfd;
					pipe_.if_id.active = TRUE;
					return status;
				}
				// tell IF to re-fetch from here + 4 - costs another stall!
				pipe_.branch = TRUE;
				pipe_.destination = pipe_.if_id.IR + 4;

			}
		}
	}
	else
	{
		if (branch_status == BRANCH_TAKEN) status = BRANCH_TAKEN_STALL;
	}


	pipe_.integer.NPC = pipe_.if_id.NPC;
	pipe_.integer.IR = pipe_.if_id.IR;
	pipe_.integer.ins = ins;
	pipe_.integer.Imm = ins.Imm;

	/* If branch instruction has completed - deactivate it so as
	   not to cause problems further down the pipe_.               */

	   /*	if (branch_complete)	pipe_.integer.active=FALSE;
		   else		*/
	pipe_.integer.active = TRUE;
	pipe_.if_id.active = FALSE;

	(void)branch_complete; // kept for parity with the original algorithm

	return status;
}

int PipelineEngine::ex_div(int* rawreg)
{
	int rA, rB;
	instruction ins;
	DOUBLE64 fpA, fpB, fpR;
	int status = EMPTY;

	fpR.d = 0.0;

	/*
	   if the division unit is active, count it down by one
	   if cycles = 0 and active is TRUE, then result is available
	*/

	ins = pipe_.div.ins;
	rA = pipe_.div.rA;
	rB = pipe_.div.rB;
	if (pipe_.div.active)
	{ /* Have I got a result ?? */

		if (pipe_.div.cycles == pipe_.DIV_LATENCY)
		{ // Trying to start a new one...
			if (!available(&cpu_, rA)) { *rawreg = rA; return RAW; }
			if (!available(&cpu_, rB)) { *rawreg = rB; return RAW; }
			if (waw(&pipe_, ins.type, ins.function, ins.rd)) { *rawreg = ins.rd; return WAW; } //new

			unavail(&cpu_, BOTH, ins.rd);
			fpA.u = cpu_.rreg[rA].val;
			fpB.u = cpu_.rreg[rB].val;

			status = OK;
			switch (ins.function)
			{
			case F_DIV_D:
				if (fpB.d != 0.0) fpR.d = fpA.d / fpB.d;
				else            status = DIVIDE_BY_ZERO;
				break;
			case R_DDIV:
				if (fpB.s != 0)	fpR.s = fpA.s / fpB.s;
				else            status = DIVIDE_BY_ZERO;
				break;
			case R_DDIVU:
				if (fpB.u != 0)	fpR.u = fpA.u / fpB.u;
				else            status = DIVIDE_BY_ZERO;

				break;
			default:
				break;
			}

			pipe_.div.ALUOutput = fpR.u;
			pipe_.div.cycles--;
		}
		else
			if (pipe_.div.cycles > 0)
			{
				pipe_.div.cycles--;
				status = OK;
			}
		if (pipe_.div.cycles == 0)
		{
			if (!pipe_.ex_mem.active)
			{ /*  finish divide  */

				pipe_.ex_mem.ins = ins;
				pipe_.ex_mem.IR = pipe_.div.IR;

				pipe_.ex_mem.ALUOutput = pipe_.div.ALUOutput;
				if (config_.forwarding)
				{
					cpu_.wreg[ins.rd].val = pipe_.div.ALUOutput;
					cpu_.wreg[ins.rd].source = FROM_DIV;
				}
				pipe_.ex_mem.active = TRUE;
				pipe_.ex_mem.NPC = pipe_.div.NPC;
				pipe_.ex_mem.rB = pipe_.div.rB;
				pipe_.div.active = FALSE;
				return status;
			}
			else return STALLED;
		}
	}

	return status;
}


// Note that both the instruction at the front AND the instruction at the back
// can suffer stalls... so seperate status for each

void PipelineEngine::ex_mul(int* rawreg, int* status)
{
	int i, rA, rB, MULS;
	instruction ins;
	DOUBLE64 fpA, fpB, fpR;
	fpR.d = 0.0;

	id_ex_reg idle;

	MULS = pipe_.MUL_LATENCY;
	for (i = 0; i < MULS; i++) status[i] = OK;
	ins = pipe_.m[MULS - 1].ins;
	idle.active = FALSE;
	if (pipe_.m[MULS - 1].active)   // last one active
	{
		if (!pipe_.ex_mem.active)
		{ /* execute multiply */

			pipe_.ex_mem.ins = ins;
			pipe_.ex_mem.IR = pipe_.m[MULS - 1].IR;

			pipe_.ex_mem.ALUOutput = pipe_.m[MULS - 1].ALUOutput;
			if (config_.forwarding)
			{
				cpu_.wreg[ins.rd].val = pipe_.m[MULS - 1].ALUOutput;
				cpu_.wreg[ins.rd].source = FROM_MUL;
			}

			pipe_.m[MULS - 1].active = FALSE;
			pipe_.ex_mem.active = TRUE;
			pipe_.ex_mem.NPC = pipe_.m[MULS - 1].NPC;
			pipe_.ex_mem.rB = pipe_.m[MULS - 1].rB;
		}
		else status[MULS - 1] = STALLED;
	}
	else status[MULS - 1] = EMPTY;

	// shift them over if possible
	for (i = MULS - 1; i > 1; i--)
	{
		if (!pipe_.m[i].active)
		{
			pipe_.m[i] = pipe_.m[i - 1];
			pipe_.m[i - 1].active = FALSE;
		}
		else if (pipe_.m[i - 1].active) status[i - 1] = STALLED;
	}

	if (!pipe_.m[1].active)
	{

		if (pipe_.m[0].active)
		{ // Trying to start a new one...
			rA = pipe_.m[0].rA;
			rB = pipe_.m[0].rB;
			ins = pipe_.m[0].ins;

			if (!available(&cpu_, rA)) { *rawreg = rA; status[0] = RAW; return; }
			if (!available(&cpu_, rB)) { *rawreg = rB; status[0] = RAW; return; }

			if (waw(&pipe_, ins.type, ins.function, ins.rd)) { *rawreg = ins.rd; status[0] = WAW; return; } // new

			unavail(&cpu_, BOTH, ins.rd);

			fpA.u = cpu_.rreg[rA].val;
			fpB.u = cpu_.rreg[rB].val;
			switch (ins.function)
			{
			case F_MUL_D:
				fpR.d = fpA.d * fpB.d;
				break;
			case R_DMUL:
				fpR.s = fpA.s * fpB.s;
				break;
			case R_DMULU:
				fpR.u = fpA.u * fpB.u;
				break;
			default:
				break;
			}

			pipe_.m[0].ALUOutput = fpR.u;

		}
		pipe_.m[1] = pipe_.m[0];
		pipe_.m[0] = idle;
	}
	else if (pipe_.m[0].active) status[0] = STALLED;

}

void PipelineEngine::ex_add(int* rawreg, int* status)
{
	int i, rA, rB, ADDS;
	instruction ins;
	DOUBLE64 fpA, fpB, fpR;
	id_ex_reg idle;
	fpR.d = 0.0;

	ADDS = pipe_.ADD_LATENCY;
	for (i = 0; i < ADDS; i++) status[i] = OK;
	ins = pipe_.a[ADDS - 1].ins;
	idle.active = FALSE;
	if (pipe_.a[ADDS - 1].active)
	{
		if (!pipe_.ex_mem.active)
		{ /* execute addition */

			pipe_.ex_mem.ins = ins;
			pipe_.ex_mem.IR = pipe_.a[ADDS - 1].IR;

			pipe_.ex_mem.ALUOutput = pipe_.a[ADDS - 1].ALUOutput;
			if (config_.forwarding)
			{
				cpu_.wreg[ins.rd].val = pipe_.a[ADDS - 1].ALUOutput;
				cpu_.wreg[ins.rd].source = FROM_ADD;
			}

			pipe_.a[ADDS - 1].active = FALSE;
			pipe_.ex_mem.active = TRUE;
			pipe_.ex_mem.NPC = pipe_.a[ADDS - 1].NPC;
			pipe_.ex_mem.rB = pipe_.a[ADDS - 1].rB;
		}
		else status[ADDS - 1] = STALLED;
	}
	else status[ADDS - 1] = EMPTY;

	/* shift forward by one and put NOP in the start */
	for (i = ADDS - 1; i > 1; i--)
	{
		if (!pipe_.a[i].active)
		{
			pipe_.a[i] = pipe_.a[i - 1];
			pipe_.a[i - 1].active = FALSE;
		}
		else if (pipe_.a[i - 1].active) status[i - 1] = STALLED;
	}

	if (!pipe_.a[1].active)
	{
		if (pipe_.a[0].active)
		{ // Trying to start a new one...
			rA = pipe_.a[0].rA;
			rB = pipe_.a[0].rB;
			ins = pipe_.a[0].ins;

			if (!available(&cpu_, rA)) { *rawreg = rA; status[0] = RAW; return; }
			if (!available(&cpu_, rB)) { *rawreg = rB; status[0] = RAW; return; }
			if (waw(&pipe_, ins.type, ins.function, ins.rd)) { *rawreg = ins.rd; status[0] = WAW; return; }

			unavail(&cpu_, BOTH, ins.rd);

			fpA.u = cpu_.rreg[rA].val;
			fpB.u = cpu_.rreg[rB].val;
			switch (ins.function)
			{
			case F_ADD_D:
				fpR.d = fpA.d + fpB.d;
				break;
			case F_SUB_D:
				fpR.d = fpA.d - fpB.d;
			default:
				break;
			}
			pipe_.a[0].ALUOutput = fpR.u;

		}
		pipe_.a[1] = pipe_.a[0];
		pipe_.a[0] = idle;
	}
	else if (pipe_.a[0].active) status[0] = STALLED;

}

int PipelineEngine::ex_int(int* rawreg)
{
	int rA, rB, opcode, type, function;
	SIGNED64 rlt;
	instruction ins;
	BOOL condition = TRUE;
	int status = OK;

	DOUBLE64 fpA, fpB, fpR;

	if (pipe_.integer.active)
	{
		if (pipe_.ex_mem.active) return STALLED;
	}
	else return EMPTY;

	ins = pipe_.integer.ins;
	type = ins.type;
	function = ins.function;
	opcode = ins.opcode;

	/* All systems go. Get instruction, and pass to appropriate unit
	   Mark destination register as not available for earlier stages...
	*/
	rA = pipe_.integer.rA;
	rB = pipe_.integer.rB;

	switch (type)
	{
	case FLOAD:
		if (waw(&pipe_, type, function, ins.rt)) { *rawreg = ins.rt; return WAW; }
		if (!available(&cpu_, rA)) { *rawreg = rA; return RAW; }
		unavail(&cpu_, READ, ins.rt);
		fpA.u = cpu_.rreg[rA].val;
		pipe_.ex_mem.ALUOutput = fpA.u + ins.Imm;
		break;
	case LOAD:
		if (!available(&cpu_, rA)) { *rawreg = rA; return RAW; }
		unavail(&cpu_, READ, ins.rt);
		fpA.u = cpu_.rreg[rA].val;
		pipe_.ex_mem.ALUOutput = fpA.u + ins.Imm;
		break;
	case FSTORE:
	case STORE:
		if (waw(&pipe_, type, function, ins.rt)) { *rawreg = ins.rt; return RAW; }
		/* bodge */

/* calculate address for memory access - same for all flavours */
		if (!available(&cpu_, rA)) { *rawreg = rA; return RAW; }
		fpA.u = cpu_.rreg[rA].val;
		pipe_.ex_mem.ALUOutput = fpA.u + ins.Imm;
		break;
	case REG1I:
		if (waw(&pipe_, type, function, ins.rt)) { *rawreg = ins.rt; return WAW; } //new
		unavail(&cpu_, BOTH, ins.rt);
		switch (opcode)
		{
		case I_LUI:
			pipe_.ex_mem.ALUOutput = (static_cast<SIGNED64>(ins.Imm) << 16); /* thanks Katia */
		default:
			break;
		}
		if (config_.forwarding && ins.rt != 0)
		{
			cpu_.wreg[ins.rt].val = pipe_.ex_mem.ALUOutput;
			cpu_.wreg[ins.rt].source = FROM_EX;
		}
		break;
	case REG2I:
		if (!available(&cpu_, rA)) { *rawreg = rA; return RAW; }
		if (waw(&pipe_, type, function, ins.rt)) { *rawreg = ins.rt; return WAW; } //new
		unavail(&cpu_, BOTH, ins.rt);

		fpA.u = cpu_.rreg[rA].val;
		switch (opcode)
		{
		case I_DADDI:
			rlt = fpA.s + ins.Imm;
			pipe_.ex_mem.ALUOutput = rlt;
			if (ins.Imm > 0 && rlt < fpA.s) status = INTEGER_OVERFLOW;
			if (ins.Imm<0 && rlt>fpA.s) status = INTEGER_OVERFLOW;
			break;
		case I_DADDIU:
			pipe_.ex_mem.ALUOutput = fpA.u + ins.Imm;
			break;
		case I_ANDI:
			pipe_.ex_mem.ALUOutput = fpA.u & (ins.Imm & 0xffff);
			break;
		case I_ORI:
			pipe_.ex_mem.ALUOutput = fpA.u | (ins.Imm & 0xffff);
			break;
		case I_XORI:
			pipe_.ex_mem.ALUOutput = fpA.u ^ (ins.Imm & 0xffff);
			break;
		case I_SLTI:
			if (fpA.s < ins.Imm) pipe_.ex_mem.ALUOutput = 1;
			else                 pipe_.ex_mem.ALUOutput = 0;
			break;
		case I_SLTIU:
			if (fpA.u < static_cast<WORD64>(static_cast<SIGNED64>(ins.Imm))) pipe_.ex_mem.ALUOutput = 1;
			else                 pipe_.ex_mem.ALUOutput = 0;
			break;
		}
		if (config_.forwarding && ins.rt != 0)
		{
			cpu_.wreg[ins.rt].val = pipe_.ex_mem.ALUOutput;
			cpu_.wreg[ins.rt].source = FROM_EX;
		}
		break;
	case REG2S:
		if (!available(&cpu_, rA)) { *rawreg = rA; return RAW; }
		if (waw(&pipe_, type, function, ins.rd)) { *rawreg = ins.rd; return WAW; } //new
		unavail(&cpu_, BOTH, ins.rd);
		fpA.u = cpu_.rreg[rA].val;
		switch (function)
		{
		case R_DSLL:
			pipe_.ex_mem.ALUOutput = fpA.u << ins.Imm;
			break;
		case R_DSRL:
			pipe_.ex_mem.ALUOutput = fpA.u >> ins.Imm;
			break;
		case R_DSRA:
			pipe_.ex_mem.ALUOutput = fpA.s >> ins.Imm;
			break;
		default:
			break;
		}
		if (config_.forwarding && ins.rd != 0)
		{
			cpu_.wreg[ins.rd].val = pipe_.ex_mem.ALUOutput;
			cpu_.wreg[ins.rd].source = FROM_EX;
		}
		break;
	case JUMP:
	case JREG:
		if (ins.opcode == I_JAL || (ins.opcode == I_SPECIAL && ins.function == R_JALR))
		{
			unavail(&cpu_, BOTH, 31);
			if (config_.forwarding)
			{
				cpu_.wreg[31].val = pipe_.integer.NPC;
				cpu_.wreg[31].source = FROM_EX;
			}
			//   else
		   //		unavail(&cpu_,WRITE,31);
		}
		//  if (config_.forwarding && opcode==I_JAL || (opcode==I_SPECIAL && function==R_JALR))
		//      cpu_.wreg[31].source = FROM_EX;
		break;
	case HALT:
		break;

	case REG3:
		if (!available(&cpu_, rA)) { *rawreg = rA; return RAW; }
		if (!available(&cpu_, rB)) { *rawreg = rB; return RAW; }
		if (waw(&pipe_, type, function, ins.rd)) { *rawreg = ins.rd; return WAW; } //new
		fpA.u = cpu_.rreg[rA].val;
		fpB.u = cpu_.rreg[rB].val;

		switch (function)
		{
		case R_AND:
			pipe_.ex_mem.ALUOutput = fpA.u & fpB.u;
			break;
		case R_OR:
			pipe_.ex_mem.ALUOutput = fpA.u | fpB.u;
			break;
		case R_XOR:
			pipe_.ex_mem.ALUOutput = fpA.u ^ fpB.u;
			break;
		case R_SLT:
			if (fpA.s < fpB.s) pipe_.ex_mem.ALUOutput = 1;
			else               pipe_.ex_mem.ALUOutput = 0;
			break;
		case R_SLTU:
			if (fpA.u < fpB.u) pipe_.ex_mem.ALUOutput = 1;
			else               pipe_.ex_mem.ALUOutput = 0;
			break;
		case R_DADD:
			rlt = fpA.s + fpB.s;
			pipe_.ex_mem.ALUOutput = rlt;
			if (rlt < fpA.s) status = INTEGER_OVERFLOW;
			break;
		case R_DADDU:
			pipe_.ex_mem.ALUOutput = fpA.u + fpB.u;
			break;
		case R_DSUB:
			rlt = fpA.s - fpB.s;
			pipe_.ex_mem.ALUOutput = rlt;
			if (rlt > fpA.s) status = INTEGER_OVERFLOW;
			break;
		case R_DSUBU:
			pipe_.ex_mem.ALUOutput = fpA.u - fpB.u;
			break;

		case R_DSLLV:
			pipe_.ex_mem.ALUOutput = fpA.u << (fpB.u & 0x3F);
			break;
		case R_DSRLV:
			pipe_.ex_mem.ALUOutput = fpA.u >> (fpB.u & 0x3F);
			break;
		case R_DSRAV:
			pipe_.ex_mem.ALUOutput = fpA.s >> (fpB.u & 0x3F);
			break;
		case R_MOVZ:
			if (fpB.u == 0) pipe_.ex_mem.ALUOutput = fpA.u;
			else condition = FALSE;
			break;
		case R_MOVN:
			if (fpB.u != 0) pipe_.ex_mem.ALUOutput = fpA.u;
			else condition = FALSE;
			break;
		default:
			break;
		}
		if (condition)
		{
			unavail(&cpu_, BOTH, ins.rd);
		}
		if (condition && config_.forwarding && ins.rd != 0)
		{
			cpu_.wreg[ins.rd].val = pipe_.ex_mem.ALUOutput;
			cpu_.wreg[ins.rd].source = FROM_EX;
		}
		break;
	case REGID:
		if (!available(&cpu_, rA)) { *rawreg = rA; return RAW; }
		if (waw(&pipe_, type, function, ins.rd)) { *rawreg = ins.rd; return WAW; }
		unavail(&cpu_, BOTH, ins.rd);
		fpA.u = cpu_.rreg[rA].val;
		pipe_.ex_mem.ALUOutput = fpA.s;
		if (config_.forwarding && ins.rd != 0)
		{
			cpu_.wreg[ins.rd].val = pipe_.ex_mem.ALUOutput;
			cpu_.wreg[ins.rd].source = FROM_EX;
		}
		break;
	case REGDI:
		if (!available(&cpu_, rA)) { *rawreg = rA; return RAW; }
		if (waw(&pipe_, type, function, ins.rt)) { *rawreg = ins.rt; return WAW; }
		unavail(&cpu_, BOTH, ins.rt);
		fpA.u = cpu_.rreg[rA].val;
		pipe_.ex_mem.ALUOutput = fpA.s;
		if (config_.forwarding && ins.rt != 0)
		{
			cpu_.wreg[ins.rt].val = pipe_.ex_mem.ALUOutput;
			cpu_.wreg[ins.rt].source = FROM_EX;
		}
		break;
	case JREGN:
		break;

	case REG2C:
		if (!available(&cpu_, rA)) { *rawreg = rA; return RAW; }
		if (!available(&cpu_, rB)) { *rawreg = rB; return RAW; }
		fpA.u = cpu_.rreg[rA].val;
		fpB.u = cpu_.rreg[rB].val;
		cpu_.fp_cc = FALSE;
		switch (function)
		{
		case F_C_LT_D:
			if (fpA.d < fpB.d) cpu_.fp_cc = TRUE;
			break;
		case F_C_LE_D:
			if (fpA.d <= fpB.d) cpu_.fp_cc = TRUE;
			break;
		case F_C_EQ_D:
			if (fpA.d == fpB.d) cpu_.fp_cc = TRUE;
			break;

		}
		break;

	case REG2F:
		if (!available(&cpu_, rA)) { *rawreg = rA; return RAW; }
		if (waw(&pipe_, type, function, ins.rd)) { *rawreg = ins.rd; return WAW; } //new

		unavail(&cpu_, BOTH, ins.rd);

		fpA.u = cpu_.rreg[rA].val;
		switch (function)
		{
		case F_CVT_D_L:
			fpR.d = (double)fpA.s;
			pipe_.ex_mem.ALUOutput = fpR.u;
			break;
		case F_CVT_L_D:
			fpR.s = static_cast<SIGNED64>(fpA.d);
			pipe_.ex_mem.ALUOutput = fpR.u;
			break;
		case F_MOV_D:
			fpR.u = fpA.u;
			pipe_.ex_mem.ALUOutput = fpR.u;
			break;
		default:
			break;
		}
		if (config_.forwarding && ins.rd != 0)
		{
			cpu_.wreg[ins.rd].val = pipe_.ex_mem.ALUOutput;
			cpu_.wreg[ins.rd].source = FROM_EX;
		}
		break;

	case NOP:
	default:
		break;
	}
	pipe_.ex_mem.IR = pipe_.integer.IR;
	pipe_.ex_mem.ins = ins;
	pipe_.ex_mem.NPC = pipe_.integer.NPC;
	pipe_.ex_mem.rB = pipe_.integer.rB;
	pipe_.ex_mem.active = TRUE;
	pipe_.ex_mem.condition = condition;
	pipe_.integer.active = FALSE;

	return status;
}

int PipelineEngine::mem_stage(int* rawreg)
{
	int i, opcode, function, status, type, rB;
	instruction ins;
	BYTE   b;
	WORD16 h;
	WORD32 w, ptr;
	WORD64  u;
	SIGNED64 s;
	BOOL condition, mmio;

	pipe_.mem_wb.active = FALSE;
	if (!pipe_.ex_mem.active) return EMPTY;

	condition = pipe_.ex_mem.condition;
	ins = pipe_.ex_mem.ins;
	pipe_.mem_wb.ins = ins;

	type = ins.type;
	status = OK;
	opcode = ins.opcode;
	function = ins.function;
	ptr = static_cast<WORD32>(pipe_.ex_mem.ALUOutput);

	switch (type)
	{
	case LOAD:
	case FLOAD:
		status = LOADS;
		unavail(&cpu_, BOTH, ins.rt);

		if (ptr >= cpu_.datasize && (ptr < MMIO || ptr >= MMIO + 16))
		{
			pipe_.mem_wb.LMD = 0;
			status = NO_SUCH_DATA_MEMORY;
		}
		else
		{
			if (ptr >= MMIO && ptr < (MMIO + 16)) mmio = TRUE;
			else mmio = FALSE;

			switch (opcode)
			{
			case I_LB:
				if (mmio)
					b = loadRaw<BYTE>(&cpu_.mm[ptr - MMIO]);
				else
				{
					if (cpu_.dstat[ptr] == VACANT) status = DATA_ERR;
					b = loadRaw<BYTE>(&cpu_.data[ptr]);
				}
				s = b;
				pipe_.mem_wb.LMD = (s << 56) >> 56;
				break;
			case I_LBU:
				if (mmio)
					b = loadRaw<BYTE>(&cpu_.mm[ptr - MMIO]);
				else
				{
					if (cpu_.dstat[ptr] == VACANT) status = DATA_ERR;
					b = loadRaw<BYTE>(&cpu_.data[ptr]);
				}
				u = b;
				pipe_.mem_wb.LMD = (u << 56) >> 56;
				break;
			case I_LH:
				if (ptr % 2 != 0)
				{
					status = DATA_MISALIGNED;
					pipe_.mem_wb.LMD = 0;
					break;
				}
				if (mmio)
					h = loadRaw<WORD16>(&cpu_.mm[ptr - MMIO]);
				else
				{
					for (i = 0; i < 2; i++)
						if (cpu_.dstat[ptr + i] == VACANT) status = DATA_ERR;
					h = loadRaw<WORD16>(&cpu_.data[ptr]);
				}
				s = h;
				pipe_.mem_wb.LMD = (s << 48) >> 48;
				break;
			case I_LHU:
				if (ptr % 2 != 0)
				{
					status = DATA_MISALIGNED;
					pipe_.mem_wb.LMD = 0;
					break;
				}
				if (mmio)
					h = loadRaw<WORD16>(&cpu_.mm[ptr - MMIO]);
				else
				{
					for (i = 0; i < 2; i++)
						if (cpu_.dstat[ptr + i] == VACANT) status = DATA_ERR;
					h = loadRaw<WORD16>(&cpu_.data[ptr]);
				}
				u = h;
				pipe_.mem_wb.LMD = (u << 48) >> 48;
				break;
			case I_LW:
				if (ptr % 4 != 0)
				{
					status = DATA_MISALIGNED;
					pipe_.mem_wb.LMD = 0;
					break;
				}
				if (mmio)
					w = loadRaw<WORD32>(&cpu_.mm[ptr - MMIO]);
				else
				{
					for (i = 0; i < 4; i++)
						if (cpu_.dstat[ptr + i] == VACANT) status = DATA_ERR;
					w = loadRaw<WORD32>(&cpu_.data[ptr]);
				}
				s = w;
				pipe_.mem_wb.LMD = (s << 32) >> 32;
				break;
			case I_LWU:
				if (ptr % 4 != 0)
				{
					status = DATA_MISALIGNED;
					pipe_.mem_wb.LMD = 0;
					break;
				}
				if (mmio)
					w = loadRaw<WORD32>(&cpu_.mm[ptr - MMIO]);
				else
				{
					for (i = 0; i < 4; i++)
						if (cpu_.dstat[ptr + i] == VACANT) status = DATA_ERR;
					w = loadRaw<WORD32>(&cpu_.data[ptr]);
				}
				//AfxMessageBox("Hello");
				u = w;
				pipe_.mem_wb.LMD = (u << 32) >> 32;
				break;
			case I_LD:
			case I_L_D:
				if (ptr % 8 != 0)
				{
					status = DATA_MISALIGNED;
					pipe_.mem_wb.LMD = 0;
					break;
				}
				if (mmio)
					pipe_.mem_wb.LMD = loadRaw<WORD64>(&cpu_.mm[ptr - MMIO]);
				else
				{
					for (i = 0; i < 8; i++)
						if (cpu_.dstat[ptr + i] == VACANT) status = DATA_ERR;
					pipe_.mem_wb.LMD = loadRaw<WORD64>(&cpu_.data[ptr]);
				}
				break;
			default:
				break;
			}
		}
		if (config_.forwarding && ins.rt != 0)
		{
			cpu_.wreg[ins.rt].val = pipe_.mem_wb.LMD;
			cpu_.wreg[ins.rt].source = FROM_MEM;
		}
		break;
	case STORE:
	case FSTORE:
		rB = pipe_.ex_mem.rB;
		if (!available(&cpu_, rB)) { *rawreg = rB; return RAW; }
		status = STORES;

		if (ptr >= cpu_.datasize && (ptr < MMIO || ptr >= MMIO + 16))
		{
			status = NO_SUCH_DATA_MEMORY;
		}
		else
		{
			if (ptr >= MMIO && ptr < (MMIO + 16)) mmio = TRUE;
			else mmio = FALSE;

			switch (opcode)
			{
			case I_SB:
				if (!mmio) cpu_.dstat[ptr] = WRITTEN;
				b = static_cast<BYTE>(cpu_.rreg[rB].val);
				if (!mmio) storeRaw<BYTE>(&cpu_.data[ptr], b);
				else storeRaw<BYTE>(&cpu_.mm[ptr - MMIO], b);
				break;
			case I_SH:
				if (ptr % 2 != 0)
				{
					status = DATA_MISALIGNED;
					break;
				}

				if (!mmio) for (i = 0; i < 2; i++) cpu_.dstat[ptr + i] = WRITTEN;
				h = (WORD16)cpu_.rreg[rB].val;
				if (!mmio) storeRaw<WORD16>(&cpu_.data[ptr], h);
				else storeRaw<WORD16>(&cpu_.mm[ptr - MMIO], h);
				break;
			case I_SW:
				if (ptr % 4 != 0)
				{
					status = DATA_MISALIGNED;
					break;
				}
				if (!mmio) for (i = 0; i < 4; i++) cpu_.dstat[ptr + i] = WRITTEN;
				w = static_cast<WORD32>(cpu_.rreg[rB].val);
				if (!mmio) storeRaw<WORD32>(&cpu_.data[ptr], w);
				else storeRaw<WORD32>(&cpu_.mm[ptr - MMIO], w);
				break;
			case I_SD:
			case I_S_D:
				if (ptr % 8 != 0)
				{
					status = DATA_MISALIGNED;
					break;
				}
				if (!mmio) for (i = 0; i < 8; i++) cpu_.dstat[ptr + i] = WRITTEN;
				if (!mmio) storeRaw<WORD64>(&cpu_.data[ptr], cpu_.rreg[rB].val);
				else storeRaw<WORD64>(&cpu_.mm[ptr - MMIO], cpu_.rreg[rB].val);
				break;
			default:
				break;
			}
		}
		break;
	case REG3:
	case REG3X:
	case REG3F:
	case REG2S:
		if (condition && config_.forwarding && ins.rd != 0) cpu_.wreg[ins.rd].source = FROM_MEM;
		break;
	case REG1I:
	case REG2I:
	case REGDI:
		if (config_.forwarding && ins.rt != 0) cpu_.wreg[ins.rt].source = FROM_MEM;
		break;
	case REGID:
	case REG2F:
		if (config_.forwarding && ins.rd != 0) cpu_.wreg[ins.rd].source = FROM_MEM;
		break;
	case JUMP:
	case JREG:
		if (config_.forwarding && (opcode == I_JAL || (opcode == I_SPECIAL && function == R_JALR)))
			cpu_.wreg[31].source = FROM_MEM;
		break;
	default:
		break;
	}

	pipe_.ex_mem.active = FALSE;
	pipe_.mem_wb.active = TRUE;
	pipe_.mem_wb.ALUOutput = pipe_.ex_mem.ALUOutput;
	pipe_.mem_wb.IR = pipe_.ex_mem.IR;
	pipe_.mem_wb.ins = ins;
	pipe_.mem_wb.NPC = pipe_.ex_mem.NPC;
	pipe_.mem_wb.condition = pipe_.ex_mem.condition;
	return status;
}

/*
   Write Back. Since writing takes place on the leading edge, update both the
   read and write registers
*/

int PipelineEngine::wb_stage()
{
	int status, type;
	BOOL condition;
	instruction ins = pipe_.mem_wb.ins;

	if (!pipe_.mem_wb.active) return EMPTY;

	condition = pipe_.mem_wb.condition;
	type = ins.type;
	status = OK;
	switch (type)
	{
	case LOAD:
	case FLOAD:
		if (ins.rt == 0) break;
		if (!config_.forwarding)
		{
			make_available(&cpu_, ins.rt, pipe_.mem_wb.LMD);
		}
		else
		{ /* be careful in case a new value is now being forwarded */
		  /* from further back... */
			if (cpu_.rreg[ins.rt].source == FROM_MEM)
				cpu_.rreg[ins.rt].source = cpu_.wreg[ins.rt].source = FROM_REGISTER;
		}
		break;
	case REG1I:
	case REG2I:
	case REGDI:
		if (ins.rt == 0) break;
		if (!config_.forwarding)
		{
			make_available(&cpu_, ins.rt, pipe_.mem_wb.ALUOutput);
		}
		else
		{
			if (cpu_.rreg[ins.rt].source == FROM_MEM)
				cpu_.rreg[ins.rt].source = cpu_.wreg[ins.rt].source = FROM_REGISTER;
		}
		break;
	case REGID:
	case REG2F:
		if (ins.rd == 0) break;
		if (!config_.forwarding)
		{
			make_available(&cpu_, ins.rd, pipe_.mem_wb.ALUOutput);
		}
		else
		{
			if (cpu_.rreg[ins.rd].source == FROM_MEM)
				cpu_.rreg[ins.rd].source = cpu_.wreg[ins.rd].source = FROM_REGISTER;
		}
		break;
	case REG3:
	case REG3X:
	case REG2S:
	case REG3F:
		if (ins.rd == 0 || !condition) break;
		if (!config_.forwarding)
		{
			make_available(&cpu_, ins.rd, pipe_.mem_wb.ALUOutput);
		}
		else
		{
			if (cpu_.rreg[ins.rd].source == FROM_MEM)
				cpu_.rreg[ins.rd].source = cpu_.wreg[ins.rd].source = FROM_REGISTER;
		}
		break;
	case JUMP:
		if (ins.opcode == I_JAL)
		{
			if (!config_.forwarding)
			{
				make_available(&cpu_, 31, pipe_.mem_wb.NPC);
			}
			else
			{
				if (cpu_.rreg[31].source == FROM_MEM)
					cpu_.rreg[31].source = cpu_.wreg[31].source = FROM_REGISTER;
			}
		}
		break;
	case JREG:
		if (ins.opcode == I_SPECIAL && ins.function == R_JALR)
		{
			if (!config_.forwarding)
			{
				make_available(&cpu_, 31, pipe_.mem_wb.NPC);
			}
			else
			{
				if (cpu_.rreg[31].source == FROM_MEM)
					cpu_.rreg[31].source = cpu_.wreg[31].source = FROM_REGISTER;
			}
		}
		break;
	case HALT:
		status = HALTED;
		break;
	default:
		break;
	}
	pipe_.mem_wb.active = FALSE;
	return status;
}

int PipelineEngine::tick(RESULT& result_ref)
{
	pipeline* pipe = &pipe_;
	processor* mips = &cpu_;
	const BOOL forwarding = config_.forwarding;
	const BOOL branch_target_buffer = config_.branch_target_buffer;
	RESULT* result = &result_ref;
	int i, status;
	BOOL empty;


	/* activate WB first as it activates on leading edge */

	status = wb_stage();
	if (status == HALTED || pipe->halting)
	{ // check that pipeline is empty...
		pipe->halting = TRUE;
		empty = TRUE;
		for (i = 0; i < pipe->MUL_LATENCY; i++) if (pipe->m[i].active) empty = FALSE;
		for (i = 0; i < pipe->ADD_LATENCY; i++) if (pipe->a[i].active) empty = FALSE;
		if (pipe->div.active && pipe->div.cycles > 0) empty = FALSE;
		if (pipe->ex_mem.active) empty = FALSE;
		if (pipe->mem_wb.active) empty = FALSE;
		if (empty)
		{
			result->WB = result->MEM = result->DIVIDER = result->EX = result->ID = result->IF = OK;
			for (i = 0; i < pipe->MUL_LATENCY; i++) result->MULTIPLIER[i] = OK;
			for (i = 0; i < pipe->ADD_LATENCY; i++) result->ADDER[i] = OK;


			return HALTED;           /* halted */
		}
	}

	result->WB = status;
	result->MEM = mem_stage(&result->memrr);

	//	int extype=pipe->integer.ins.type;
	//	if (extype==STORE || extype==FSTORE)
	//	{ // in this case pull the store instruction through first
	//		result->EX=EX_INT(pipe,mips,forwarding,&result->exrr);
	//		EX_MUL(pipe,mips,forwarding,&result->mulrr,result->MULTIPLIER);
	//		EX_ADD(pipe,mips,forwarding,&result->addrr,result->ADDER);
	//		result->DIVIDER=EX_DIV(pipe,mips,forwarding,&result->divrr);
	//	}
	//	else
	//	{
	ex_mul(&result->mulrr, result->MULTIPLIER);
	ex_add(&result->addrr, result->ADDER);
	result->DIVIDER = ex_div(&result->divrr);
	result->EX = ex_int(&result->exrr);
	//	}
	result->ID = id_stage(&result->idrr);
	result->IF = if_stage();

	/* Copy Write to Read registers */

	for (i = 0; i < 64; i++) mips->rreg[i] = mips->wreg[i];

	return OK;
}

} // namespace qtmips64
