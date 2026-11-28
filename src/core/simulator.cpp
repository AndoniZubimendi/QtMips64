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
	: loader_(memory_, codeSize_, dataSize_),
	  terminal_(memory_),
	  engine_(cpu_, pipe_, terminal_),
	  runner_(cpu_, pipe_, engine_, terminal_)
{
	cpu_.reset();
	pipe_.reset(static_cast<int>(addLatency_),
	            static_cast<int>(mulLatency_),
	            static_cast<int>(divLatency_));

	allocateMemory();

	terminal_.reset();

	clear();
	statusText_ = "Listo";
}

Simulator::~Simulator() = default;

void Simulator::allocateMemory()
{
	memory_.resize(codeSize_, dataSize_, cpu_);
	loader_.resize(codeSize_, dataSize_);
}

void Simulator::clear()
{
	runner_.resetSession();
	cpu_.PC = 0;
	multiSteps_ = 5;
}

void Simulator::resetState()
{
	pipe_.reset(static_cast<int>(addLatency_),
	            static_cast<int>(mulLatency_),
	            static_cast<int>(divLatency_));

	cpu_.reset();
	memory_.resetCodeStats();
	clear();
	terminal_.reset();
	statusText_ = "Listo";
	loader_.clearError();
}

void Simulator::reset()
{
	resetState();
}

void Simulator::fullReset()
{
	memory_.resetData();
	memory_.resetDataStats();
	loader_.clearDatalines();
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

	cpu_.reset();
	pipe_.reset(static_cast<int>(addLatency_),
	            static_cast<int>(mulLatency_),
	            static_cast<int>(divLatency_));
	allocateMemory();
	loader_.resetAssembler();
	clear();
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

StepOutcome Simulator::step()
{
	runner_.configure({forwarding_, delaySlot_, branchTargetBuffer_},
	                  static_cast<int>(addLatency_),
	                  static_cast<int>(mulLatency_));
	return runner_.step();
}

StepOutcome Simulator::stepMulti(const int count)
{
	runner_.configure({forwarding_, delaySlot_, branchTargetBuffer_},
	                  static_cast<int>(addLatency_),
	                  static_cast<int>(mulLatency_));
	return runner_.stepMulti(count);
}

void Simulator::setRegisterValue(const std::size_t index, const WORD64 value)
{
	if (index >= cpu_.rreg.size()) return;
	cpu_.rreg[index].val = value;
	cpu_.wreg[index].val = value;
}

void Simulator::writeData64(const WORD32 address, const WORD64 value)
{
	constexpr std::size_t Width = sizeof(WORD64);
	if (address > cpu_.data.size() || cpu_.data.size() - address < Width)
		return;

	storeRaw<WORD64>(&cpu_.data[address], value);
	std::fill_n(cpu_.dstat.begin() + address, Width, WRITTEN);
}

} // namespace qtmips64
