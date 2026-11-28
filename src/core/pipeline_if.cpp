// QtMips64 - port portable a Qt6 de WinMIPS64.
#include "pipeline_engine.h"

#include "pipeline_internal.h"
#include "types.h"
#include "utils.h"

namespace qtmips64 {

int PipelineEngine::if_stage() const {
	int status;
	instruction ins;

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
		WORD32 codeword;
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


} // namespace qtmips64
