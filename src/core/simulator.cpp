// QtMips64 - port portable a Qt6 de WinMIPS64.
#include "simulator.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <istream>
#include <string>

namespace qtmips64 {

Simulator::Simulator()
	: assembler_(memory_, codeSize_, dataSize_),
	  terminal_(memory_),
	  engine_(cpu_, pipe_, terminal_)
{
	init_processor(&cpu_, static_cast<int>(codeSize_), static_cast<int>(dataSize_));
	init_pipeline(&pipe_, static_cast<int>(addLatency_),
	              static_cast<int>(mulLatency_), static_cast<int>(divLatency_));

	allocateMemory();

	cpu_.status = RUNNING;
	cpu_.fp_cc = false;
	terminal_.reset();

	clear();
	statusText_ = "Listo";
}

Simulator::~Simulator() = default;

void Simulator::allocateMemory()
{
	memory_.resize(codeSize_, dataSize_);
	assembler_.resize(codeSize_, dataSize_);

	cpu_.codesize = codeSize_;
	cpu_.datasize = dataSize_;
	bindProcessorPointers();
}

void Simulator::bindProcessorPointers()
{
	cpu_.code = memory_.code();
	cpu_.cstat = memory_.codeStats();
	cpu_.data = memory_.data();
	cpu_.dstat = memory_.dataStats();
}

void Simulator::clear()
{
	stats_.reset();
	cpu_.PC = 0;
	history_.reset();
	multiSteps_ = 5;
}

void Simulator::resetState()
{
	init_pipeline(&pipe_, static_cast<int>(addLatency_),
	              static_cast<int>(mulLatency_), static_cast<int>(divLatency_));

	cpu_.PC = 0;
	for (std::size_t i = 0; i < cpu_.rreg.size(); i++)
	{
		cpu_.rreg[i].val = cpu_.wreg[i].val = 0;
		cpu_.rreg[i].source = cpu_.wreg[i].source = FROM_REGISTER;
	}
	memory_.resetCodeStats();
	cpu_.status = RUNNING;
	clear();
	terminal_.reset();
	cpu_.fp_cc = false;
	statusText_ = "Listo";
	errorText_.clear();
}

void Simulator::reset()
{
	resetState();
}

void Simulator::fullReset()
{
	memory_.resetData();
	memory_.resetDataStats();
	assembler_.clearDatalines();
	resetState();
}

void Simulator::setArchitecture(const unsigned codeBits, const unsigned dataBits,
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

	init_processor(&cpu_, static_cast<int>(codeSize_), static_cast<int>(dataSize_));
	init_pipeline(&pipe_, static_cast<int>(addLatency_),
	              static_cast<int>(mulLatency_), static_cast<int>(divLatency_));
	allocateMemory();
	assembler_.reset();
	clear();
	cpu_.status = RUNNING;
	cpu_.fp_cc = false;
	terminal_.reset();
	statusText_ = "Arquitectura actualizada";
}

void Simulator::toggleBreakpoint(const WORD32 address)
{
	if (address >= codeSize_) return;
	if ((cpu_.cstat[address] & BreakpointFlag) == 0)
	{
		statusText_ = "Asignando Break-Point";
		cpu_.cstat[address] |= BreakpointFlag;
	}
	else
	{
		statusText_ = "Eliminando Break-Point";
		cpu_.cstat[address] &= static_cast<BYTE>(~BreakpointFlag);
	}
}

int Simulator::one_cycle(const pipeline* pipearg, processor* cpuarg, const bool show)
{
	int status = 0;
	RESULT result{};

	if (cpuarg->status == HALTED) return HALTED;

	engine_.configure({forwarding_, delaySlot_, branchTargetBuffer_});
	status = engine_.tick(result);

	stats_.cycles++;
	process_result(&result, show);
	history_.update(*pipearg, *cpuarg, result, stats_.cycles);
	if (terminal_.update()) return WAITING_FOR_INPUT;
	if (status == HALTED)
	{
		cpuarg->status = HALTED;
		return HALTED;
	}

	return status;
}

int Simulator::step(const bool showStatus)
{
	if (cpu_.status == HALTED)
	{
		if (showStatus) statusText_ = "Simulación finalizada";
		return HALTED;
	}

	const int status = one_cycle(&pipe_, &cpu_, showStatus ? true : false);
	if (status == WAITING_FOR_INPUT)
		statusText_ = "Esperando Entrada";
	return status;
}

int Simulator::stepMulti(const int count, const bool showStatus)
{
	int status = 0;
	simulationRunning_ = true;
	for (int i = 0; i < count - 1; i++)
	{
		status = one_cycle(&pipe_, &cpu_, false);
		if (status) break;
	}
	if (status == 0)
		status = one_cycle(&pipe_, &cpu_, showStatus ? true : false);

	if (status == WAITING_FOR_INPUT)
		statusText_ = "Esperando Entrada";

	simulationRunning_ = false;
	return status;
}

} // namespace qtmips64
