// QtMips64 - port portable a Qt6 de WinMIPS64.
#include "simulator.h"

namespace qtmips64 {

void Simulator::check_stalls(const int status, const PipelineUnit unit,
                             const int rawreg, StepOutcome& outcome)
{
	if (!stats_.countDataHazard(status)) return;

	outcome.events.push_back(
		SimulationEvent{SimulationEventKind::DataHazard, unit, status, rawreg});
}

void Simulator::process_result(const RESULT* result, StepOutcome& outcome)
{
	if (result->WB == OK || result->WB == HALTED) stats_.countInstruction();
	if (!delaySlot_ && result->ID == BRANCH_TAKEN_STALL)
	{
		stats_.countBranchTakenStall();
		outcome.events.push_back(
			SimulationEvent{SimulationEventKind::BranchTakenStall});
	}
	if (result->ID == BRANCH_MISPREDICTED_STALL)
	{
		stats_.countBranchMispredictionStall();
		outcome.events.push_back(
			SimulationEvent{SimulationEventKind::BranchMispredictionStall});
	}

	if (result->MEM == LOADS || result->MEM == DATA_ERR) stats_.countLoad();
	if (result->MEM == STORES) stats_.countStore();

	check_stalls(result->ID, PipelineUnit::Id, result->idrr, outcome);
	check_stalls(result->EX, PipelineUnit::Ex, result->exrr, outcome);
	check_stalls(result->ADDER[0], PipelineUnit::Add, result->addrr, outcome);
	check_stalls(result->MULTIPLIER[0], PipelineUnit::Mul, result->mulrr, outcome);
	check_stalls(result->DIVIDER, PipelineUnit::Div, result->divrr, outcome);
	check_stalls(result->MEM, PipelineUnit::Mem, result->memrr, outcome);

	if (result->MEM != RAW)
	{
		// WinMIPS64 oficial no cuenta los STALLED de ID como estructurales:
		// son backpressure de un atasco de datos en EX/MEM.
		if (result->EX == STALLED)
		{
			stats_.countStructuralStall();
			outcome.events.push_back(
				SimulationEvent{SimulationEventKind::StructuralStall, PipelineUnit::Ex});
		}
		if (result->DIVIDER == STALLED)
		{
			stats_.countStructuralStall();
			outcome.events.push_back(
				SimulationEvent{SimulationEventKind::StructuralStall, PipelineUnit::Div});
		}
		if (result->MULTIPLIER[mulLatency_ - 1] == STALLED)
		{
			stats_.countStructuralStall();
			outcome.events.push_back(
				SimulationEvent{SimulationEventKind::StructuralStall, PipelineUnit::Mul});
		}
		if (result->ADDER[addLatency_ - 1] == STALLED)
		{
			stats_.countStructuralStall();
			outcome.events.push_back(
				SimulationEvent{SimulationEventKind::StructuralStall, PipelineUnit::Add});
		}
	}
	if (result->IF == NO_SUCH_CODE_MEMORY)
	{
		outcome.events.push_back(
			SimulationEvent{SimulationEventKind::NoSuchCodeMemory});
		cpu_.status = HALTED;
	}
	if (result->EX == INTEGER_OVERFLOW)
		outcome.events.push_back(
			SimulationEvent{SimulationEventKind::IntegerOverflow});
	if (result->DIVIDER == DIVIDE_BY_ZERO)
		outcome.events.push_back(
			SimulationEvent{SimulationEventKind::DivideByZero});
	if (result->MEM == DATA_ERR)
		outcome.events.push_back(
			SimulationEvent{SimulationEventKind::UninitializedMemory});
	if (result->MEM == NO_SUCH_DATA_MEMORY)
		outcome.events.push_back(
			SimulationEvent{SimulationEventKind::NoSuchDataMemory});
	if (result->MEM == DATA_MISALIGNED)
		outcome.events.push_back(
			SimulationEvent{SimulationEventKind::MisalignedMemory});
}

} // namespace qtmips64
