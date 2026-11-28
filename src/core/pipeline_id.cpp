// QtMips64 - port portable a Qt6 de WinMIPS64.
#include "pipeline_engine.h"

#include "pipeline_internal.h"
#include "types.h"
#include "utils.h"

namespace qtmips64 {

int PipelineEngine::id_stage(int* rawreg) const {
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


} // namespace qtmips64
