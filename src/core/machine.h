// QtMips64 - port portable a Qt6 de WinMIPS64.
#pragma once

#include "memory.h"
#include "pipeline_engine.h"
#include "terminal.h"
#include "types.h"

namespace qtmips64 {

// Owns the simulated hardware and its architecture/configuration.  Higher
// layers (ProgramLoader, RunController, Simulator) use this as the machine
// under test.
class Machine
{
public:
	Machine();

	unsigned codeSize() const { return codeSize_; }
	unsigned dataSize() const { return dataSize_; }
	unsigned addLatency() const { return addLatency_; }
	unsigned mulLatency() const { return mulLatency_; }
	unsigned divLatency() const { return divLatency_; }

	bool forwarding() const { return forwarding_; }
	void setForwarding(bool value) { forwarding_ = value; }

	bool delaySlot() const { return delaySlot_; }
	void setDelaySlot(bool value) { delaySlot_ = value; }

	bool branchTargetBuffer() const { return branchTargetBuffer_; }
	void setBranchTargetBuffer(bool value) { branchTargetBuffer_ = value; }

	void setArchitecture(unsigned codeBits, unsigned dataBits,
	                     unsigned addLatency, unsigned mulLatency,
	                     unsigned divLatency);

	void reset();

	const processor& cpu() const { return cpu_; }
	processor& cpu() { return cpu_; }

	const pipeline& pipe() const { return pipe_; }
	pipeline& pipe() { return pipe_; }

	Memory& memory() { return memory_; }
	const Memory& memory() const { return memory_; }

	Terminal& terminal() { return terminal_; }
	const Terminal& terminal() const { return terminal_; }

	PipelineEngine& engine() { return engine_; }

private:
	void allocateMemory();

	unsigned codeSize_ = 0x400;
	unsigned dataSize_ = 0x400;
	unsigned addLatency_ = 4;
	unsigned mulLatency_ = 7;
	unsigned divLatency_ = 24;

	bool forwarding_ = true;
	bool delaySlot_ = false;
	bool branchTargetBuffer_ = false;

	processor cpu_{};
	pipeline pipe_{};
	Memory memory_;
	Terminal terminal_;
	PipelineEngine engine_;
};

} // namespace qtmips64
