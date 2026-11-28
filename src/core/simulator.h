#pragma once

//
// Portable QtMips64 simulation engine.
//
// This class is the Qt port of WinMIPS64's CWinMIPS64Doc minus every MFC dependency:
// assembler, loader, breakpoints, pipeline ticking and the memory-mapped I/O
// state live here.  The Qt views only read this state and call the public
// operations below.
//

#include "assembler.h"
#include "history.h"
#include "load_result.h"
#include "memory.h"
#include "pipeline_engine.h"
#include "simulation_stats.h"
#include "step_outcome.h"
#include "terminal.h"
#include "types.h"
#include "utils.h"

#include <filesystem>
#include <iosfwd>
#include <string>
#include <vector>

namespace qtmips64 {

class Simulator
{
public:
	// ---------------------------------------------------------------------
	// Architecture and configuration
	// ---------------------------------------------------------------------

	unsigned codeSize() const { return codeSize_; }
	unsigned dataSize() const { return dataSize_; }
	unsigned addLatency() const { return addLatency_; }
	unsigned mulLatency() const { return mulLatency_; }
	unsigned divLatency() const { return divLatency_; }

	bool forwarding() const { return forwarding_; }
	void setForwarding(const bool value) { forwarding_ = value; }

	bool delaySlot() const { return delaySlot_; }
	void setDelaySlot(const bool value) { delaySlot_ = value; }

	bool branchTargetBuffer() const { return branchTargetBuffer_; }
	void setBranchTargetBuffer(const bool value) { branchTargetBuffer_ = value; }

	bool registersAsNumbers() const { return registersAsNumbers_; }
	void setRegistersAsNumbers(const bool value) { registersAsNumbers_ = value; }

	// ---------------------------------------------------------------------
	// Simulation state
	// ---------------------------------------------------------------------

	const processor& cpu() const { return cpu_; }

	const pipeline& pipe() const { return pipe_; }

	// Controlled mutation used by the register/data editors in the UI.
	void setRegisterValue(std::size_t index, WORD64 value);
	void writeData64(WORD32 address, WORD64 value);

	const std::vector<std::string>& codelines() const { return assembler_.codelines(); }
	const std::vector<std::string>& datalines() const { return assembler_.datalines(); }
	const std::vector<std::string>& assembly() const { return assembler_.assembly(); }
	const std::vector<std::string>& mnemonic() const { return assembler_.mnemonic(); }
	unsigned assembledCodeSize() const { return assembler_.assembledCodeSize(); }

	SimulationStats& stats() { return stats_; }
	const SimulationStats& stats() const { return stats_; }

	History& history() { return history_; }
	const History& history() const { return history_; }

	Terminal& terminal() { return terminal_; }
	const Terminal& terminal() const { return terminal_; }

	// Last loaded file.  It is used by reload() and shown in the title bar.
	const std::filesystem::path& lastFile() const { return lastFile_; }

	int multiSteps() const { return multiSteps_; }
	void setMultiSteps(const int value) { multiSteps_ = value; }

	bool simulationRunning() const { return simulationRunning_; }
	void setSimulationRunning(const bool value) { simulationRunning_ = value; }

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

	// Re-load lastFile.  Returns Success when there is nothing to reload.
	LoadResult reload(std::string* error = nullptr);

	// Execute one clock cycle.
	StepOutcome step();

	// Execute up to count cycles, stopping early on halt or input.
	StepOutcome stepMulti(int count);

	void toggleBreakpoint(WORD32 address);

	// Feed one byte to the dumb terminal (keyboard mode 1 or 2).
	// Returns true when the simulation should resume automatically.
	bool inputChar(unsigned int nChar);

	void refreshTerminalMetrics();

	bool waitingForInput() const { return terminal_.waitingForInput(); }
	bool halted() const { return cpu_.status == HALTED; }

	const std::string& errorText() const { return errorText_; }

	// Change code/data sizes and FP latencies, then reallocate everything.
	void setArchitecture(unsigned codeBits, unsigned dataBits,
	                     unsigned addLatency, unsigned mulLatency,
	                     unsigned divLatency);

private:
	// Architecture defaults (same as the original application).
	unsigned codeSize_ = 0x400;
	unsigned dataSize_ = 0x400;
	unsigned addLatency_ = 4;
	unsigned mulLatency_ = 7;
	unsigned divLatency_ = 24;

	bool forwarding_ = true;
	bool delaySlot_ = false;
	bool branchTargetBuffer_ = false;
	bool registersAsNumbers_ = false;

	processor cpu_{};
	pipeline pipe_{};

	std::filesystem::path lastFile_;
	int multiSteps_ = 5;
	bool simulationRunning_ = false;
	bool restart_ = false;
	std::string statusText_;

	// Owned storage.  processor keeps non-owning spans into Memory.
	Memory memory_;
	Assembler assembler_;
	Terminal terminal_;
	PipelineEngine engine_;
	SimulationStats stats_;
	History history_;

	std::string errorText_;

	void allocateMemory();
	void bindProcessorPointers();
	void clear();
	void resetState();

	LoadResult openfile(const std::filesystem::path& path);

	void process_result(const RESULT* result, StepOutcome& outcome);
	StepOutcome one_cycle(const pipeline* pipearg, processor* cpuarg);
	void check_stalls(int status, PipelineUnit unit, int rawreg, StepOutcome& outcome);

	void setParseError(int line, const std::string& detail = std::string());
	void setDataLine(unsigned index, const char* line);
	void setCodeLine(unsigned index, const char* line);
};

} // namespace qtmips64
