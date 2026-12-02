// QtMips64 - port portable a Qt6 de WinMIPS64.
#pragma once

#include "types.h"

#include <cstdint>
#include <vector>

namespace qtmips64 {

enum class StepState : std::uint8_t
{
	Running,
	Halted,
	WaitingForInput
};

enum class PipelineUnit : std::uint8_t
{
	Id,
	Ex,
	Add,
	Mul,
	Div,
	Mem
};

enum class SimulationEventKind : std::uint8_t
{
	DataHazard,
	BranchTakenStall,
	BranchMispredictionStall,
	StructuralStall,
	NoSuchCodeMemory,
	IntegerOverflow,
	DivideByZero,
	UninitializedMemory,
	NoSuchDataMemory,
	MisalignedMemory,
	UnpredictableDelaySlot,
	UnpredictableDivision
};

// One observable event produced by a cycle.  The UI is responsible for
// turning it into user-facing text.
struct SimulationEvent
{
	SimulationEventKind kind = SimulationEventKind::DataHazard;
	PipelineUnit unit = PipelineUnit::Id;
	PipelineStatus status = PipelineStatus::Ok;
	int reg = -1;
};

// Result of executing one cycle or a multi-cycle batch.  It is independent of
// how the UI wants to present it.
struct StepOutcome
{
	StepState state = StepState::Running;
	std::vector<SimulationEvent> events;

	bool hasEvents() const { return !events.empty(); }
};

} // namespace qtmips64
