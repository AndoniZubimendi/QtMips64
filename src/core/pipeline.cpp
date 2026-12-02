// QtMips64 - port portable a Qt6 de WinMIPS64.
#include "pipeline_engine.h"

#include "pipeline_internal.h"
#include "types.h"

namespace qtmips64 {

PipelineStatus PipelineEngine::tick(RESULT& result_ref)
{
	pipeline* pipe = &pipe_;
	processor* mips = &cpu_;
	RESULT* result = &result_ref;
	int i;
	PipelineStatus status;


	/* activate WB first as it activates on leading edge */

	status = wb_stage();
	if (status == PipelineStatus::Halted || pipe->halting)
	{
		bool empty;
		// check that pipeline is empty...
		pipe->halting = true;
		empty = true;
		for (i = 0; i < pipe->MUL_LATENCY; i++) if (pipe->m[i].active) empty = false;
		for (i = 0; i < pipe->ADD_LATENCY; i++) if (pipe->a[i].active) empty = false;
		if (pipe->div.active && pipe->div.cycles > 0) empty = false;
		if (pipe->ex_mem.active) empty = false;
		if (pipe->mem_wb.active) empty = false;
		if (empty)
		{
			result->WB = result->MEM = result->DIVIDER = result->EX = result->ID = result->IF = PipelineStatus::Ok;
			for (i = 0; i < pipe->MUL_LATENCY; i++) result->MULTIPLIER[i] = PipelineStatus::Ok;
			for (i = 0; i < pipe->ADD_LATENCY; i++) result->ADDER[i] = PipelineStatus::Ok;


			return PipelineStatus::Halted;           /* halted */
		}
	}

	result->WB = status;
	result->MEM = mem_stage(result->memrr);

	bool fatal = isFatalStatus(result->MEM);
	if (!fatal)
	{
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
		ex_mul(result->mulrr, result->MULTIPLIER);
		ex_add(result->addrr, result->ADDER);
		result->DIVIDER = ex_div(result->divrr);
		fatal = isFatalStatus(result->DIVIDER);
	}
	if (!fatal)
	{
		result->EX = ex_int(result->exrr);
		fatal = isFatalStatus(result->EX);
	}
	if (!fatal)
	{
		result->ID = id_stage(result->idrr);
		fatal = isFatalStatus(result->ID);
	}
	if (!fatal)
		result->IF = if_stage();

	if (fatal) pipe->active = false;

	/* Copy Write to Read registers */

	for (i = 0; i < static_cast<int>(mips->rreg.size()); i++) mips->rreg[i] = mips->wreg[i];

	return PipelineStatus::Ok;
}


} // namespace qtmips64
