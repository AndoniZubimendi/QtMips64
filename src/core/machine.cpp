// QtMips64 - port portable a Qt6 de WinMIPS64.
#include "types.h"

namespace qtmips64 {

void processor::reset()
{
	for (std::size_t i = 0; i < rreg.size(); i++)
	{
		rreg[i].val = wreg[i].val = 0;
		rreg[i].source = wreg[i].source = FROM_REGISTER;
	}
	PC = 0;
	status = RUNNING;
	fp_cc = false;
}

void pipeline::reset(const int addLatency, const int mulLatency,
                     const int divLatency)
{
	branch = false;
	destination = 0;
	ADD_LATENCY = addLatency;
	MUL_LATENCY = mulLatency;
	DIV_LATENCY = divLatency;

	if_id.active = false;
	integer.active = false;
	ex_mem.active = false;
	mem_wb.active = false;
	for (int i = 0; i < addLatency; i++) a[i].active = false;
	for (int i = 0; i < mulLatency; i++) m[i].active = false;
	div.active = false;
	div.cycles = 0;
	active = true;
	halting = false;
	mem_wb.condition = true;
	ex_mem.condition = true;
}

} // namespace qtmips64
