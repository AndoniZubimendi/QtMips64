// QtMips64 - port portable a Qt6 de WinMIPS64.
#include "run_controller.h"

#include "terminal.h"

namespace qtmips64 {

RunController::RunController(processor& cpu, pipeline& pipe,
                             PipelineEngine& engine, Terminal& terminal)
	: cpu_(cpu), pipe_(pipe), engine_(engine), terminal_(terminal)
{
}

void RunController::configure(const PipelineConfig& config,
                              const int addLatency, const int mulLatency)
{
	config_ = config;
	addLatency_ = addLatency;
	mulLatency_ = mulLatency;
}

void RunController::resetSession()
{
	stats_.reset();
	history_.reset();
	eventLog_.reset();
}

StepOutcome RunController::step()
{
	return oneCycle();
}

StepOutcome RunController::stepMulti(const int count)
{
	StepOutcome outcome;
	simulationRunning_ = true;
	for (int i = 0; i < count - 1; i++)
	{
		outcome = oneCycle();
		if (outcome.state != StepState::Running) break;
	}
	if (outcome.state == StepState::Running)
		outcome = oneCycle();

	simulationRunning_ = false;
	return outcome;
}

WORD32 RunController::eventAddress(const PipelineUnit unit) const
{
	switch (unit)
	{
	case PipelineUnit::Id: return pipe_.if_id.IR;
	case PipelineUnit::Ex: return pipe_.integer.IR;
	case PipelineUnit::Add: return pipe_.a[0].IR;
	case PipelineUnit::Mul: return pipe_.m[0].IR;
	case PipelineUnit::Div: return pipe_.div.IR;
	case PipelineUnit::Mem: return pipe_.ex_mem.IR;
	}
	return 0;
}

StepOutcome RunController::oneCycle()
{
	StepOutcome outcome;
	RESULT result{};

	if (cpu_.status == ProcessorStatus::Halted)
	{
		outcome.state = StepState::Halted;
		return outcome;
	}

	engine_.configure(config_);
	const PipelineStatus status = engine_.tick(result);

	stats_.cycles++;
	processResult(result, outcome);
	// The cycles chart labels its first internal column as cycle 1.
	const unsigned eventCycle = stats_.cycles;
	for (const SimulationEvent& event : outcome.events)
		eventLog_.add(eventCycle, event, eventAddress(event.unit));
	history_.update(pipe_, cpu_, result, stats_.cycles);
	if (isFatalStatus(result.IF) || isFatalStatus(result.ID) ||
	    isFatalStatus(result.EX) || isFatalStatus(result.DIVIDER) ||
	    isFatalStatus(result.MEM))
	{
		outcome.state = StepState::Halted;
		return outcome;
	}
	if (terminal_.update())
	{
		outcome.state = StepState::WaitingForInput;
		return outcome;
	}
	if (status == PipelineStatus::Halted)
	{
		cpu_.status = ProcessorStatus::Halted;
		outcome.state = StepState::Halted;
	}

	return outcome;
}

void RunController::checkStalls(const PipelineStatus status, const PipelineUnit unit,
                                const int reg, StepOutcome& outcome)
{
	if (!stats_.countDataHazard(status)) return;

	outcome.events.push_back(
		SimulationEvent{SimulationEventKind::DataHazard, unit, status, reg});
}

void RunController::processResult(const RESULT& result, StepOutcome& outcome)
{
	if (result.WB == PipelineStatus::Ok || result.WB == PipelineStatus::Halted) stats_.countInstruction();
	if (!config_.delay_slot && result.ID == PipelineStatus::BranchTakenStall)
	{
		stats_.countBranchTakenStall();
		outcome.events.push_back(
			SimulationEvent{SimulationEventKind::BranchTakenStall});
	}
	if (result.ID == PipelineStatus::BranchMispredictedStall)
	{
		stats_.countBranchMispredictionStall();
		outcome.events.push_back(
			SimulationEvent{SimulationEventKind::BranchMispredictionStall});
	}

	if (result.MEM == PipelineStatus::Loads || result.MEM == PipelineStatus::DataError) stats_.countLoad();
	if (result.MEM == PipelineStatus::Stores) stats_.countStore();

	checkStalls(result.ID, PipelineUnit::Id, result.idrr, outcome);
	checkStalls(result.EX, PipelineUnit::Ex, result.exrr, outcome);
	checkStalls(result.ADDER[0], PipelineUnit::Add, result.addrr, outcome);
	checkStalls(result.MULTIPLIER[0], PipelineUnit::Mul, result.mulrr, outcome);
	checkStalls(result.DIVIDER, PipelineUnit::Div, result.divrr, outcome);
	checkStalls(result.MEM, PipelineUnit::Mem, result.memrr, outcome);

	if (result.MEM != PipelineStatus::Raw)
	{
		// WinMIPS64 oficial no cuenta los STALLED de ID como estructurales:
		// son backpressure de un atasco de datos en EX/MEM.
		if (result.EX == PipelineStatus::Stalled)
		{
			stats_.countStructuralStall();
			outcome.events.push_back(
				SimulationEvent{SimulationEventKind::StructuralStall, PipelineUnit::Ex});
		}
		if (result.DIVIDER == PipelineStatus::Stalled)
		{
			stats_.countStructuralStall();
			outcome.events.push_back(
				SimulationEvent{SimulationEventKind::StructuralStall, PipelineUnit::Div});
		}
		if (result.MULTIPLIER[mulLatency_ - 1] == PipelineStatus::Stalled)
		{
			stats_.countStructuralStall();
			outcome.events.push_back(
				SimulationEvent{SimulationEventKind::StructuralStall, PipelineUnit::Mul});
		}
		if (result.ADDER[addLatency_ - 1] == PipelineStatus::Stalled)
		{
			stats_.countStructuralStall();
			outcome.events.push_back(
				SimulationEvent{SimulationEventKind::StructuralStall, PipelineUnit::Add});
		}
	}
	if (result.IF == PipelineStatus::NoSuchCodeMemory)
	{
		outcome.events.push_back(
			SimulationEvent{SimulationEventKind::NoSuchCodeMemory});
		cpu_.status = ProcessorStatus::Halted;
	}
	if (result.ID == PipelineStatus::UnpredictableDelaySlot)
	{
		outcome.events.push_back(
			SimulationEvent{SimulationEventKind::UnpredictableDelaySlot,
			                PipelineUnit::Id});
		cpu_.status = ProcessorStatus::Halted;
	}
	if (result.EX == PipelineStatus::IntegerOverflow)
	{
		outcome.events.push_back(
			SimulationEvent{SimulationEventKind::IntegerOverflow});
		cpu_.status = ProcessorStatus::Halted;
	}
	if (result.DIVIDER == PipelineStatus::DivideByZero)
		outcome.events.push_back(
			SimulationEvent{SimulationEventKind::DivideByZero});
	if (result.DIVIDER == PipelineStatus::UnpredictableDivision)
	{
		outcome.events.push_back(
			SimulationEvent{SimulationEventKind::UnpredictableDivision,
			                PipelineUnit::Div});
		cpu_.status = ProcessorStatus::Halted;
	}
	if (result.MEM == PipelineStatus::DataError)
		outcome.events.push_back(
			SimulationEvent{SimulationEventKind::UninitializedMemory});
	if (result.MEM == PipelineStatus::NoSuchDataMemory)
	{
		outcome.events.push_back(
			SimulationEvent{SimulationEventKind::NoSuchDataMemory});
		cpu_.status = ProcessorStatus::Halted;
	}
	if (result.MEM == PipelineStatus::DataMisaligned)
	{
		outcome.events.push_back(
			SimulationEvent{SimulationEventKind::MisalignedMemory});
		cpu_.status = ProcessorStatus::Halted;
	}
}

} // namespace qtmips64
