// QtMips64 - port portable a Qt6 de WinMIPS64.
#include "machine.h"

#include <algorithm>

namespace qtmips64 {

void processor::reset()
{
	for (std::size_t i = 0; i < rreg.size(); i++)
	{
		rreg[i].val = wreg[i].val = 0;
		rreg[i].source = wreg[i].source = RegisterSource::Register;
	}
	PC = 0;
	status = ProcessorStatus::Running;
	fp_cc = false;
}

void pipeline::reset(const int addLatency, const int mulLatency,
                     const int divLatency)
{
	branch = false;
	next_is_delay_slot = false;
	destination = 0;
	ADD_LATENCY = addLatency;
	MUL_LATENCY = mulLatency;
	DIV_LATENCY = divLatency;

	if_id.active = false;
	if_id.in_delay_slot = false;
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

Machine::Machine()
	: terminal_(memory_),
	  engine_(cpu_, pipe_, terminal_)
{
	cpu_.reset();
	pipe_.reset(static_cast<int>(addLatency_),
	            static_cast<int>(mulLatency_),
	            static_cast<int>(divLatency_));
	allocateMemory();
	terminal_.reset();
}

void Machine::allocateMemory()
{
	memory_.resize(codeSize_, dataSize_, cpu_);
}

void Machine::setArchitecture(const unsigned codeBits, const unsigned dataBits,
                              const unsigned addLatency, const unsigned mulLatency,
                              const unsigned divLatency)
{
	codeSize_ = 1u << std::clamp(codeBits, 8u, 13u);
	dataSize_ = 1u << std::clamp(dataBits, 4u, 11u);
	addLatency_ = std::clamp(addLatency, 2u, 8u);
	mulLatency_ = std::clamp(mulLatency, 2u, 8u);
	divLatency_ = std::clamp(divLatency, 10u, 30u);

	forwarding_ = true;
	delaySlot_ = false;
	branchTargetBuffer_ = false;

	cpu_.reset();
	pipe_.reset(static_cast<int>(addLatency_),
	            static_cast<int>(mulLatency_),
	            static_cast<int>(divLatency_));
	allocateMemory();
	terminal_.reset();
}

void Machine::reset()
{
	pipe_.reset(static_cast<int>(addLatency_),
	            static_cast<int>(mulLatency_),
	            static_cast<int>(divLatency_));
	cpu_.reset();
	memory_.resetCodeStats();
	terminal_.reset();
}

} // namespace qtmips64
