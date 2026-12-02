// QtMips64 - port portable a Qt6 de WinMIPS64.
#include "pipeline_engine.h"

#include "pipeline_internal.h"
#include "types.h"

namespace qtmips64 {

PipelineStatus PipelineEngine::if_stage() const {
	PipelineStatus status;
	instruction ins;

	/* instruction fetch */

	if (pipe_.if_id.active) return PipelineStatus::Stalled;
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
		WORD32 codeword;
		pipe_.if_id.IR = cpu_.PC;
		codeword = loadRaw<WORD32>(&cpu_.code[cpu_.PC]);
		parse(codeword, &ins);
	}
	else
	{ /* if pipeline is inactive, deactivate the pipe */
		pipe_.if_id.active = false;
		return PipelineStatus::Ok;
	}

	pipe_.if_id.ins = ins;


	/* Instruction just fetched may need to be nullified */

	pipe_.if_id.active = true;
	pipe_.if_id.in_delay_slot = config_.delay_slot && pipe_.next_is_delay_slot;
	pipe_.next_is_delay_slot = false;
	if (!config_.delay_slot && pipe_.branch)
	{
		pipe_.if_id.active = false;
		pipe_.if_id.ins.type = InstructionType::Nop;
	}

	if (pipe_.if_id.ins.type == InstructionType::Halt) pipe_.active = false;

	/* check for branches */

	pipe_.if_id.NPC = cpu_.PC + 4;
	pipe_.if_id.predicted = false;

	if (!pipe_.branch && config_.branch_target_buffer && (cpu_.cstat[cpu_.PC] & BranchPredictedFlag))
	{ // predict branch taken
		pipe_.if_id.NPC = cpu_.PC + 4 + 4 * ins.Imm;
		pipe_.if_id.predicted = true;

	}
	else
	{
		if (pipe_.branch && pipe_.active) pipe_.if_id.NPC = pipe_.destination;
	}
	status = PipelineStatus::Ok;
	if (pipe_.if_id.NPC >= cpu_.code.size())
	{
		status = PipelineStatus::NoSuchCodeMemory;
		pipe_.active = false;
		//		pipe_.halting=true;
	}
	else cpu_.PC = pipe_.if_id.NPC;

	pipe_.branch = false;

	return status;
}


} // namespace qtmips64
