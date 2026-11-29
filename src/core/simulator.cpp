// QtMips64 - port portable a Qt6 de WinMIPS64.
#include "simulator.h"

#include "packing.h"
#include "pipeline_internal.h"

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
	clearTimeTravel();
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
	clearTimeTravel();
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
	clearTimeTravel();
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
	if (snapshots_.empty())
		recordSnapshot();

	if (snapshotCursor_ + 1 < snapshots_.size())
	{
		snapshots_.erase(snapshots_.begin() +
		                 static_cast<std::ptrdiff_t>(snapshotCursor_ + 1),
		                 snapshots_.end());
		runner_.eventLog().truncateAfter(runner_.stats().cycles);
	}

	runner_.configure({machine_.forwarding(), machine_.delaySlot(),
	                   machine_.branchTargetBuffer()},
	                  static_cast<int>(machine_.addLatency()),
	                  static_cast<int>(machine_.mulLatency()));
	StepOutcome outcome = runner_.step();
	recordSnapshot();
	return outcome;
}

StepOutcome Simulator::stepMulti(const int count)
{
	StepOutcome outcome;
	runner_.setSimulationRunning(true);
	for (int i = 0; i < count; ++i)
	{
		outcome = step();
		if (outcome.state != StepState::Running) break;
	}
	runner_.setSimulationRunning(false);
	return outcome;
}

bool Simulator::canStepBack() const
{
	return !snapshots_.empty() && snapshotCursor_ > 0;
}

bool Simulator::canStepForward() const
{
	return !snapshots_.empty() && snapshotCursor_ + 1 < snapshots_.size();
}

void Simulator::stepBack()
{
	if (!canStepBack()) return;
	--snapshotCursor_;
	restoreSnapshot(snapshots_[snapshotCursor_]);
	statusText_ = "Retrocedido al ciclo " + std::to_string(runner_.stats().cycles);
}

void Simulator::stepForward()
{
	if (!canStepForward()) return;
	++snapshotCursor_;
	restoreSnapshot(snapshots_[snapshotCursor_]);
	statusText_ = "Avanzado al ciclo " + std::to_string(runner_.stats().cycles);
}

void Simulator::goToSnapshot(const std::size_t index)
{
	if (index >= snapshots_.size() || index == snapshotCursor_) return;
	snapshotCursor_ = index;
	restoreSnapshot(snapshots_[snapshotCursor_]);
	statusText_ = "Ciclo " + std::to_string(runner_.stats().cycles) +
		" (histórico)";
}

bool Simulator::goToCycle(const unsigned cycle)
{
	for (std::size_t i = 0; i < snapshots_.size(); ++i)
	{
		if (snapshots_[i].stats.cycles == cycle)
		{
			goToSnapshot(i);
			return true;
		}
	}
	return false;
}

void Simulator::clearTimeTravel()
{
	snapshots_.clear();
	snapshotCursor_ = 0;
	recordSnapshot();
}

SimulatorSnapshot Simulator::captureSnapshot()
{
	SimulatorSnapshot snapshot;
	snapshot.cpu = machine_.cpu();
	snapshot.pipe = machine_.pipe();
	Memory& memory = machine_.memory();
	snapshot.code.assign(memory.code().begin(), memory.code().end());
	snapshot.codeStats.assign(memory.codeStats().begin(), memory.codeStats().end());
	snapshot.data.assign(memory.data().begin(), memory.data().end());
	snapshot.dataStats.assign(memory.dataStats().begin(), memory.dataStats().end());
	snapshot.screen.assign(memory.screen().begin(), memory.screen().end());
	snapshot.terminal = machine_.terminal().snapshot();
	snapshot.stats = runner_.stats();
	snapshot.historyEntries = runner_.history().entries();
	snapshot.statusText = statusText_;
	snapshot.restart = restart_;
	return snapshot;
}

void Simulator::restoreSnapshot(const SimulatorSnapshot& snapshot)
{
	Memory& memory = machine_.memory();
	if (snapshot.code.size() == memory.code().size())
		std::copy(snapshot.code.begin(), snapshot.code.end(), memory.code().begin());
	if (snapshot.codeStats.size() == memory.codeStats().size())
		std::copy(snapshot.codeStats.begin(), snapshot.codeStats.end(),
		          memory.codeStats().begin());
	if (snapshot.data.size() == memory.data().size())
		std::copy(snapshot.data.begin(), snapshot.data.end(), memory.data().begin());
	if (snapshot.dataStats.size() == memory.dataStats().size())
		std::copy(snapshot.dataStats.begin(), snapshot.dataStats.end(),
		          memory.dataStats().begin());
	if (snapshot.screen.size() == memory.screen().size())
		std::copy(snapshot.screen.begin(), snapshot.screen.end(), memory.screen().begin());

	machine_.cpu() = snapshot.cpu;
	memory.bind(machine_.cpu());
	machine_.pipe() = snapshot.pipe;
	machine_.terminal().restore(snapshot.terminal);
	runner_.stats() = snapshot.stats;
	runner_.history().setEntries(snapshot.historyEntries);
	statusText_ = snapshot.statusText;
	restart_ = snapshot.restart;
	runner_.setSimulationRunning(false);
}

void Simulator::recordSnapshot()
{
	snapshots_.push_back(captureSnapshot());
	if (snapshots_.size() > MaxSnapshots)
		snapshots_.pop_front();
	snapshotCursor_ = snapshots_.size() - 1;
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

Simulator::ProducerInfo Simulator::lastProducer(const int reg) const
{
	const History& history = runner_.history();
	const unsigned cycle = runner_.stats().cycles;
	for (int i = static_cast<int>(history.entries()) - 1; i >= 0; --i)
	{
		const record& row = history[static_cast<unsigned>(i)];
		if (row.IR + 3 >= machine_.codeSize()) continue;
		const int index = historyIndexForDisplayCycle(row, cycle);
		if (index < 0) continue;

		instruction decoded{};
		parse(pack32(&machine_.cpu().code[row.IR]), &decoded);
		if (decoded.target != reg) continue;

		for (int k = index; k >= 0; --k)
		{
			if (row.status[k].stage != Stage::WriteBack) continue;
			return ProducerInfo{row.IR,
			                    row.start_cycle + static_cast<unsigned>(k) + 1,
			                    true};
		}
	}
	return {};
}


} // namespace qtmips64
