// QtMips64 - port portable a Qt6 de WinMIPS64.
#include "pipeline_engine.h"

#include "pipeline_internal.h"
#include "types.h"
#include "utils.h"

namespace qtmips64 {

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
