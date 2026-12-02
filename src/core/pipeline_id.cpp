// QtMips64 - port portable a Qt6 de WinMIPS64.
#include "pipeline_engine.h"

#include "pipeline_internal.h"
#include "types.h"

namespace qtmips64 {

PipelineStatus PipelineEngine::id_stage(int& rawreg) const {
	PipelineStatus status;
	InstructionType type;
	BranchCondition branch_status;
	instruction ins;
	bool predictable;
	WORD64 A = 0;
	WORD64 B = 0;
	bool branch_complete;

	if (!pipe_.if_id.active) return PipelineStatus::Empty;      /* nothing to do   */

	ins = pipe_.if_id.ins;
	type = ins.type;

	/* MIPS64 declara UNPREDICTABLE una transferencia de control dentro del
	   delay slot de otra.  La detenemos antes de que llegue a EX para que el
	   resultado no dependa del estado interno del pipeline. */
	if (config_.delay_slot && pipe_.if_id.in_delay_slot &&
	    is_control_transfer(type))
	{
		pipe_.if_id.active = false;
		pipe_.active = false;
		return PipelineStatus::UnpredictableDelaySlot;
	}

	if (pipe_.integer.active)
	{

		if (type != InstructionType::Reg3F && type != InstructionType::Reg3X)  return PipelineStatus::Stalled; /* exit is blocked */
		/* get A and B registers as required */
			//	else
			//	{
		/* Stall in ID on WAR hazard V1.53 Fix */
			//		if (config_.forwarding && (pipe_.integer.rA==ins.rd || pipe_.integer.rB==ins.rd))
			//		{
			//			rawreg=ins.rd;
			//			return WAR;
			//		}
			//	}
	}

	switch (type)
	{
	case InstructionType::Load:
	case InstructionType::FLoad:
	case InstructionType::Reg2I:
	case InstructionType::Reg2S:
	case InstructionType::Reg2F:
		if (!config_.forwarding)
		{ // Stall it in ID - must wait for reg to be Written Back
			if (!available(&cpu_, ins.rs)) { rawreg = ins.rs; return PipelineStatus::Raw; }
		}
		pipe_.integer.rA = ins.rs;
		pipe_.integer.rB = -1;
		break;

	case InstructionType::RegId:
		if (!config_.forwarding)
		{ // Stall it in ID - must wait for reg to be Written Back
			if (!available(&cpu_, ins.rt)) { rawreg = ins.rt; return PipelineStatus::Raw; }
		}
		pipe_.integer.rA = ins.rt;
		pipe_.integer.rB = -1;
		break;

	case InstructionType::RegDI:
		if (!config_.forwarding)
		{ // Stall it in ID - must wait for reg to be Written Back
			if (!available(&cpu_, ins.rd)) { rawreg = ins.rd; return PipelineStatus::Raw; }
		}
		pipe_.integer.rA = ins.rd;
		pipe_.integer.rB = -1;
		break;


	case InstructionType::Store:
	case InstructionType::Reg3:
	case InstructionType::FStore:
	case InstructionType::Reg2C:
		if (!config_.forwarding)
		{
			if (!available(&cpu_, ins.rt)) { rawreg = ins.rt; return PipelineStatus::Raw; }
			if (!available(&cpu_, ins.rs)) { rawreg = ins.rs; return PipelineStatus::Raw; }
		}
		pipe_.integer.rA = ins.rs;
		pipe_.integer.rB = ins.rt;
		break;

	case InstructionType::Reg3F:
	case InstructionType::Reg3X:
		if (!config_.forwarding)
		{
			if (!available(&cpu_, ins.rt)) { rawreg = ins.rt; return PipelineStatus::Raw; }
			if (!available(&cpu_, ins.rs)) { rawreg = ins.rs; return PipelineStatus::Raw; }
		}
		break;
	case InstructionType::JReg:
	case InstructionType::JRegN:
		if (!available(&cpu_, ins.rt)) { rawreg = ins.rt; return PipelineStatus::Raw; }
		B = cpu_.rreg[ins.rt].val;
		break;
	case InstructionType::Branch:
		if (!available(&cpu_, ins.rs)) { rawreg = ins.rs; return PipelineStatus::Raw; }
		if (!available(&cpu_, ins.rt)) { rawreg = ins.rt; return PipelineStatus::Raw; }
		A = cpu_.rreg[ins.rs].val;
		B = cpu_.rreg[ins.rt].val;
		break;
	default:
		break;
	}

	/* jumps and branches (and FPs) */
	branch_complete = false;
	branch_status = BranchCondition::NotABranch;
	predictable = false;
	/*
	   Lots of good reasons for holding an instruction back in ID
	   For example output register is waiting to be read by instruction in front -
	   must not overtake it!
	   Any of the registers are waiting for pipeline completions!
	*/

	switch (type)
	{
	case InstructionType::Reg2F:
	case InstructionType::Reg2S:
		if (already_target(&pipe_, ins.rs)) { rawreg = ins.rs; return PipelineStatus::Raw; }
		if (already_target(&pipe_, ins.rd)) { rawreg = ins.rd; return PipelineStatus::Waw; }
		if (already_waitedfor(&pipe_, ins.rd)) { rawreg = ins.rd; return PipelineStatus::War; } // new
		break;
	case InstructionType::Reg2C:
	case InstructionType::Store:
	case InstructionType::FStore:
		if (already_target(&pipe_, ins.rs)) { rawreg = ins.rs; return PipelineStatus::Raw; }
		if (already_target(&pipe_, ins.rt)) { rawreg = ins.rt; return PipelineStatus::Raw; }
		break;
	case InstructionType::Reg2I:
	case InstructionType::Load:
	case InstructionType::FLoad:
		if (already_target(&pipe_, ins.rs)) { rawreg = ins.rs; return PipelineStatus::Raw; }
		if (already_target(&pipe_, ins.rt)) { rawreg = ins.rt; return PipelineStatus::Raw; }
		if (already_waitedfor(&pipe_, ins.rt)) { rawreg = ins.rt; return PipelineStatus::War; }
		break;
	case InstructionType::Reg1I:
		if (already_target(&pipe_, ins.rt)) { rawreg = ins.rt; return PipelineStatus::Raw; }
		if (already_waitedfor(&pipe_, ins.rt)) { rawreg = ins.rt; return PipelineStatus::War; }
		break;
	case InstructionType::Reg3:
		if (already_target(&pipe_, ins.rs)) { rawreg = ins.rs; return PipelineStatus::Raw; }
		if (already_target(&pipe_, ins.rt)) { rawreg = ins.rt; return PipelineStatus::Raw; }
		if (already_target(&pipe_, ins.rd)) { rawreg = ins.rd; return PipelineStatus::Waw; }
		if (already_waitedfor(&pipe_, ins.rd)) { rawreg = ins.rd; return PipelineStatus::War; }
		break;
	case InstructionType::RegDI:
	case InstructionType::RegId:
		if (already_target(&pipe_, ins.rt)) { rawreg = ins.rt; return PipelineStatus::Raw; }
		if (already_target(&pipe_, ins.rd)) { rawreg = ins.rd; return PipelineStatus::Waw; }
		if (already_waitedfor(&pipe_, ins.rd)) { rawreg = ins.rd; return PipelineStatus::War; }
		break;
	case InstructionType::Reg3F:
	case InstructionType::Reg3X:
		switch (ins.function)
		{
		case F_ADD_D:
		case F_SUB_D:
			if (pipe_.a[0].active) return PipelineStatus::Stalled;
			if (already_target(&pipe_, ins.rs)) { rawreg = ins.rs; return PipelineStatus::Raw; }
			if (already_target(&pipe_, ins.rt)) { rawreg = ins.rt; return PipelineStatus::Raw; }
			if (already_target(&pipe_, ins.rd)) { rawreg = ins.rd; return PipelineStatus::Waw; }
			if (already_waitedfor(&pipe_, ins.rd)) { rawreg = ins.rd; return PipelineStatus::War; }
			pipe_.a[0].rA = ins.rs;
			pipe_.a[0].rB = ins.rt;
			pipe_.a[0].active = true;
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
			if (pipe_.m[0].active) return PipelineStatus::Stalled;
			if (already_target(&pipe_, ins.rs)) { rawreg = ins.rs; return PipelineStatus::Raw; }
			if (already_target(&pipe_, ins.rt)) { rawreg = ins.rt; return PipelineStatus::Raw; }
			if (already_target(&pipe_, ins.rd)) { rawreg = ins.rd; return PipelineStatus::Waw; }
			if (already_waitedfor(&pipe_, ins.rd)) { rawreg = ins.rd; return PipelineStatus::War; }
			pipe_.m[0].rA = ins.rs;
			pipe_.m[0].rB = ins.rt;
			pipe_.m[0].active = true;
			pipe_.m[0].NPC = pipe_.if_id.NPC;
			pipe_.m[0].IR = pipe_.if_id.IR;
			pipe_.m[0].ins = ins;
			//	unavail(&cpu_,BOTH,ins.rd);
			break;
		case F_DIV_D:
		case R_DDIV:
		case R_DDIVU:
			if (pipe_.div.active) return PipelineStatus::Stalled;
			if (already_target(&pipe_, ins.rs)) { rawreg = ins.rs; return PipelineStatus::Raw; }
			if (already_target(&pipe_, ins.rt)) { rawreg = ins.rt; return PipelineStatus::Raw; }
			if (already_target(&pipe_, ins.rd)) { rawreg = ins.rd; return PipelineStatus::Waw; }
			if (already_waitedfor(&pipe_, ins.rd)) { rawreg = ins.rd; return PipelineStatus::War; }
			pipe_.div.rA = ins.rs;
			pipe_.div.rB = ins.rt;
			pipe_.div.active = true;
			pipe_.div.NPC = pipe_.if_id.NPC;
			pipe_.div.IR = pipe_.if_id.IR;
			pipe_.div.ins = ins;
			pipe_.div.cycles = pipe_.DIV_LATENCY;
			break;
		default:
			break;
		}
		pipe_.if_id.active = false;
		return PipelineStatus::Ok;
	case InstructionType::Branch:
		if (already_target(&pipe_, ins.rs)) { rawreg = ins.rs; return PipelineStatus::Raw; }
		if (already_target(&pipe_, ins.rt)) { rawreg = ins.rt; return PipelineStatus::Raw; }

		branch_complete = true;
		branch_status = BranchCondition::NotTaken;
		predictable = true;
		if (ins.opcode == I_BEQ && (A == B))
		{
			branch_status = BranchCondition::Taken;
			pipe_.branch = true;
			pipe_.destination = pipe_.if_id.NPC + 4 * pipe_.if_id.ins.Imm;
		}
		if (ins.opcode == I_BNE && (A != B))
		{
			branch_status = BranchCondition::Taken;
			pipe_.branch = true;
			pipe_.destination = pipe_.if_id.NPC + 4 * pipe_.if_id.ins.Imm;
		}
		pipe_.if_id.active = false;
		break;

	case InstructionType::Bc:
		branch_complete = true;
		branch_status = BranchCondition::NotTaken;
		predictable = true;
		if (ins.tf && cpu_.fp_cc)
		{
			branch_status = BranchCondition::Taken;
			pipe_.branch = true;
			pipe_.destination = pipe_.if_id.NPC + 4 * pipe_.if_id.ins.Imm;
		}
		if (!ins.tf && !cpu_.fp_cc)
		{
			branch_status = BranchCondition::Taken;
			pipe_.branch = true;
			pipe_.destination = pipe_.if_id.NPC + 4 * pipe_.if_id.ins.Imm;
		}
		pipe_.if_id.active = false;
		break;

	case InstructionType::JRegN:
		if (already_target(&pipe_, ins.rt)) { rawreg = ins.rt; return PipelineStatus::Raw; }

		branch_complete = true;
		branch_status = BranchCondition::NotTaken;
		predictable = true;
		if (B == 0 && ins.opcode == I_BEQZ)
		{
			branch_status = BranchCondition::Taken;
			pipe_.branch = true;
			pipe_.destination = pipe_.if_id.NPC + 4 * pipe_.if_id.ins.Imm;
		}
		if (B != 0 && ins.opcode == I_BNEZ)
		{
			branch_status = BranchCondition::Taken;
			pipe_.branch = true;
			pipe_.destination = pipe_.if_id.NPC + 4 * pipe_.if_id.ins.Imm;
		}
		pipe_.if_id.active = false;
		break;
	case InstructionType::Jump:
		predictable = true;
		branch_status = BranchCondition::Taken;
		if (ins.opcode == I_J)
		{
			branch_complete = true;
			pipe_.branch = true;
			pipe_.destination = pipe_.if_id.NPC + 4 * pipe_.if_id.ins.Imm;
			pipe_.if_id.active = false;
		}
		if (ins.opcode == I_JAL)
		{
			pipe_.branch = true;
			pipe_.destination = pipe_.if_id.NPC + 4 * pipe_.if_id.ins.Imm;
			//     if (config_.forwarding)
			//     {
			//         cpu_.wreg[31].val=pipe_.if_id.NPC;
			//         cpu_.wreg[31].source=RegisterSource::Id;
			//     }
			//     else
		 //			unavail(&cpu_,WRITE,31);
		}
		break;
	case InstructionType::JReg:
		if (already_target(&pipe_, ins.rt)) { rawreg = ins.rt; return PipelineStatus::Raw; }

		branch_status = BranchCondition::Taken;
		if (ins.opcode == I_SPECIAL && ins.function == R_JR)
		{
			branch_complete = true;
			pipe_.branch = true;
			pipe_.destination = static_cast<WORD32>(B);
			pipe_.if_id.active = false;
		}
		//    break;
		if (ins.opcode == I_SPECIAL && ins.function == R_JALR)
		{
			pipe_.branch = true;
			pipe_.destination = static_cast<WORD32>(B);
			//    if (config_.forwarding)
			//    {
			//        cpu_.wreg[31].val=pipe_.if_id.NPC;
			//        cpu_.wreg[31].source=RegisterSource::Id;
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

	status = PipelineStatus::Ok;

	if (config_.delay_slot && is_control_transfer(type))
		pipe_.next_is_delay_slot = true;

	if (config_.branch_target_buffer && predictable && !pipe_.if_id.active)
	{
		if (branch_status == BranchCondition::Taken)
		{
			status = PipelineStatus::BranchTakenStall;
			if ((cpu_.cstat[pipe_.if_id.IR] & BranchPredictedFlag) == 0)
			{ // throw in an extra stall...
				cpu_.cstat[pipe_.if_id.IR] |= BranchPredictedFlag;
				pipe_.if_id.active = true;
				return status;
			}
			if (pipe_.if_id.predicted)
			{
				pipe_.branch = false;
				status = PipelineStatus::Ok;
			}
		}
		if (branch_status == BranchCondition::NotTaken)
		{
			if (pipe_.if_id.predicted)
			{ // its was predicted, but it didn't happen!
				status = PipelineStatus::BranchMispredictedStall;
				if (cpu_.cstat[pipe_.if_id.IR] & BranchPredictedFlag)
				{
					cpu_.cstat[pipe_.if_id.IR] &= static_cast<BYTE>(~BranchPredictedFlag);
					pipe_.if_id.active = true;
					return status;
				}
				// tell IF to re-fetch from here + 4 - costs another stall!
				pipe_.branch = true;
				pipe_.destination = pipe_.if_id.IR + 4;

			}
		}
	}
	else
	{
		if (branch_status == BranchCondition::Taken) status = PipelineStatus::BranchTakenStall;
	}


	pipe_.integer.NPC = pipe_.if_id.NPC;
	pipe_.integer.IR = pipe_.if_id.IR;
	pipe_.integer.ins = ins;
	pipe_.integer.Imm = ins.Imm;

	/* If branch instruction has completed - deactivate it so as
	   not to cause problems further down the pipe_.               */

	   /*	if (branch_complete)	pipe_.integer.active=false;
		   else		*/
	pipe_.integer.active = true;
	pipe_.if_id.active = false;

	(void)branch_complete; // kept for parity with the original algorithm

	return status;
}


} // namespace qtmips64
