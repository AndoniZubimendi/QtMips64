#pragma once

//
// Portable QtMips64 simulation engine.
//
// This class is the Qt port of WinMIPS64's CWinMIPS64Doc minus every MFC dependency:
// assembler, loader, breakpoints, pipeline ticking and the memory-mapped I/O
// state live here.  The Qt views only read this state and call the public
// operations below.
//

#include "history.h"
#include "load_result.h"
#include "machine.h"
#include "memory.h"
#include "pipeline_engine.h"
#include "program_loader.h"
#include "run_controller.h"
#include "simulation_stats.h"
#include "simulator_snapshot.h"
#include "step_outcome.h"
#include "terminal.h"
#include "types.h"

#include <filesystem>
#include <iosfwd>
#include <deque>
#include <string>
#include <vector>

namespace qtmips64 {

class Simulator
{
public:
	// ---------------------------------------------------------------------
	// Architecture and configuration
	// ---------------------------------------------------------------------

	unsigned codeSize() const { return machine_.codeSize(); }
	unsigned dataSize() const { return machine_.dataSize(); }
	unsigned addLatency() const { return machine_.addLatency(); }
	unsigned mulLatency() const { return machine_.mulLatency(); }
	unsigned divLatency() const { return machine_.divLatency(); }

	bool forwarding() const { return machine_.forwarding(); }
	void setForwarding(const bool value) { machine_.setForwarding(value); }

	bool delaySlot() const { return machine_.delaySlot(); }
	void setDelaySlot(const bool value) { machine_.setDelaySlot(value); }

	bool branchTargetBuffer() const { return machine_.branchTargetBuffer(); }
	void setBranchTargetBuffer(const bool value) { machine_.setBranchTargetBuffer(value); }

	bool registersAsNumbers() const { return registersAsNumbers_; }
	void setRegistersAsNumbers(const bool value) { registersAsNumbers_ = value; }

	// ---------------------------------------------------------------------
	// Simulation state
	// ---------------------------------------------------------------------

	const processor& cpu() const { return machine_.cpu(); }

	const pipeline& pipe() const { return machine_.pipe(); }

	// Controlled mutation used by the register/data editors in the UI.
	void setRegisterValue(std::size_t index, WORD64 value);
	void writeData64(WORD32 address, WORD64 value);

	const std::vector<std::string>& codelines() const { return loader_.codelines(); }
	const std::vector<std::string>& datalines() const { return loader_.datalines(); }
	const std::vector<std::string>& assembly() const { return loader_.assembly(); }
	const std::vector<std::string>& mnemonic() const { return loader_.mnemonic(); }
	const std::vector<int>& codeLineNumbers() const { return loader_.codeLineNumbers(); }
	unsigned assembledCodeSize() const { return loader_.assembledCodeSize(); }

	SimulationStats& stats() { return runner_.stats(); }
	const SimulationStats& stats() const { return runner_.stats(); }

	History& history() { return runner_.history(); }
	const History& history() const { return runner_.history(); }

	EventLog& eventLog() { return runner_.eventLog(); }
	const EventLog& eventLog() const { return runner_.eventLog(); }

	struct ProducerInfo
	{
		WORD32 address = 0;
		unsigned cycle = 0;
		bool found = false;
	};

	// Last executed instruction that wrote the given register and reached WB.
	ProducerInfo lastProducer(int reg) const;

	Terminal& terminal() { return machine_.terminal(); }
	const Terminal& terminal() const { return machine_.terminal(); }

	// Last loaded file.  It is used by reload() and shown in the title bar.
	const std::filesystem::path& lastFile() const { return loader_.lastFile(); }

	int multiSteps() const { return multiSteps_; }
	void setMultiSteps(const int value) { multiSteps_ = value; }

	bool simulationRunning() const { return runner_.simulationRunning(); }
	void setSimulationRunning(const bool value) { runner_.setSimulationRunning(value); }

	bool restart() const { return restart_; }
	void setRestart(const bool value) { restart_ = value; }

	// Human readable feedback for the status bar (Spanish, like the original).
	const std::string& statusText() const { return statusText_; }
	void setStatusText(const std::string& text) { statusText_ = text; }

	Simulator();
	~Simulator();

	Simulator(const Simulator&) = delete;
	Simulator& operator=(const Simulator&) = delete;

	// ---------------------------------------------------------------------
	// Control
	// ---------------------------------------------------------------------

	// Reset the processor but keep code/data memory contents (Ctrl+R).
	void reset();

	// Reset the processor and clear data memory (Ctrl+F).
	void fullReset();

	// Load and assemble a file.
	LoadResult loadFile(const std::filesystem::path& path, std::string* error = nullptr);
	LoadResult loadText(const std::string& text, const std::filesystem::path& logicalPath = {}, std::string* error = nullptr);

	// Re-load lastFile.  Returns Success when there is nothing to reload.
	LoadResult reload(std::string* error = nullptr);

	// Execute one clock cycle.
	StepOutcome step();

	// Execute up to count cycles, stopping early on halt or input.
	StepOutcome stepMulti(int count);

	// Cycle-by-cycle time travel.  The engine records a bounded number of
	// snapshots while stepping; the UI can restore previous/next states.
	bool canStepBack() const;
	bool canStepForward() const;
	void stepBack();
	void stepForward();
	void goToSnapshot(std::size_t index);
	bool goToCycle(unsigned cycle);
	void clearTimeTravel();

	std::size_t timeTravelSize() const { return snapshots_.size(); }
	std::size_t timeTravelPosition() const { return snapshotCursor_; }
	unsigned timeTravelLastCycle() const {
		return snapshots_.empty() ? 0 : snapshots_.back().stats.cycles;
	}

	void toggleBreakpoint(WORD32 address);

	// Feed one byte to the dumb terminal (keyboard mode 1 or 2).
	// Returns true when the simulation should resume automatically.
	bool inputChar(unsigned int nChar);

	void refreshTerminalMetrics();

	bool waitingForInput() const { return machine_.terminal().waitingForInput(); }
	bool halted() const { return machine_.cpu().status == ProcessorStatus::Halted; }

	const std::string& errorText() const { return loader_.errorText(); }

	// Change code/data sizes and FP latencies, then reallocate everything.
	void setArchitecture(unsigned codeBits, unsigned dataBits,
	                     unsigned addLatency, unsigned mulLatency,
	                     unsigned divLatency);

private:
	bool registersAsNumbers_ = false;

	int multiSteps_ = 5;
	bool restart_ = false;
	std::string statusText_;

	Machine machine_;
	ProgramLoader loader_;
	RunController runner_;

	static constexpr std::size_t MaxSnapshots = 1000;
	std::deque<SimulatorSnapshot> snapshots_;
	std::size_t snapshotCursor_ = 0;

	void clear();
	void resetState();
	SimulatorSnapshot captureSnapshot();
	void restoreSnapshot(const SimulatorSnapshot& snapshot);
	void recordSnapshot();
};

} // namespace qtmips64
