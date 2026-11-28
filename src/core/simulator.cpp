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
	: loader_(machine_.memory(), machine_.codeSize(), machine_.dataSize()),
	  runner_(machine_.cpu(), machine_.pipe(), machine_.engine(), machine_.terminal())
{
	clear();
	statusText_ = "Listo";
}

Simulator::~Simulator() = default;

void Simulator::clear()
{
	runner_.resetSession();
	machine_.cpu().PC = 0;
	multiSteps_ = 5;
}

void Simulator::resetState()
{
	machine_.reset();
	clear();
	statusText_ = "Listo";
	loader_.clearError();
}

void Simulator::reset()
{
	resetState();
}

void Simulator::fullReset()
{
	machine_.memory().resetData();
	machine_.memory().resetDataStats();
	loader_.clearDatalines();
	resetState();
}

void Simulator::setArchitecture(const unsigned codeBits, const unsigned dataBits,
                                 const unsigned addLatency, const unsigned mulLatency,
                                 const unsigned divLatency)
{
	machine_.setArchitecture(codeBits, dataBits, addLatency, mulLatency, divLatency);
	loader_.resize(machine_.codeSize(), machine_.dataSize());
	loader_.resetAssembler();
	clear();
	statusText_ = "Arquitectura actualizada";
}

void Simulator::toggleBreakpoint(const WORD32 address)
{
	if (address >= machine_.codeSize()) return;
	auto& cpu = machine_.cpu();
	if ((cpu.cstat[address] & BreakpointFlag) == 0)
	{
		statusText_ = "Asignando Break-Point";
		cpu.cstat[address] |= BreakpointFlag;
	}
	else
	{
		statusText_ = "Eliminando Break-Point";
		cpu.cstat[address] &= static_cast<BYTE>(~BreakpointFlag);
	}
}

StepOutcome Simulator::step()
{
	runner_.configure({machine_.forwarding(), machine_.delaySlot(),
	                   machine_.branchTargetBuffer()},
	                  static_cast<int>(machine_.addLatency()),
	                  static_cast<int>(machine_.mulLatency()));
	return runner_.step();
}

StepOutcome Simulator::stepMulti(const int count)
{
	runner_.configure({machine_.forwarding(), machine_.delaySlot(),
	                   machine_.branchTargetBuffer()},
	                  static_cast<int>(machine_.addLatency()),
	                  static_cast<int>(machine_.mulLatency()));
	return runner_.stepMulti(count);
}

void Simulator::setRegisterValue(const std::size_t index, const WORD64 value)
{
	auto& cpu = machine_.cpu();
	if (index >= cpu.rreg.size()) return;
	cpu.rreg[index].val = value;
	cpu.wreg[index].val = value;
}

void Simulator::writeData64(const WORD32 address, const WORD64 value)
{
	auto& cpu = machine_.cpu();
	constexpr std::size_t Width = sizeof(WORD64);
	if (address > cpu.data.size() || cpu.data.size() - address < Width)
		return;

	storeRaw<WORD64>(&cpu.data[address], value);
	std::fill_n(cpu.dstat.begin() + address, Width, WRITTEN);
}

} // namespace qtmips64
