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
	const int status = engine_.tick(result);

	stats_.cycles++;
	processResult(result, outcome);
	history_.update(pipe_, cpu_, result, stats_.cycles);
	if (terminal_.update())
	{
		outcome.state = StepState::WaitingForInput;
		return outcome;
	}
	if (status == HALTED)
	{
		cpu_.status = ProcessorStatus::Halted;
		outcome.state = StepState::Halted;
	}

	return outcome;
}

void RunController::checkStalls(const int status, const PipelineUnit unit,
                                const int reg, StepOutcome& outcome)
{
	if (!stats_.countDataHazard(status)) return;

	outcome.events.push_back(
		SimulationEvent{SimulationEventKind::DataHazard, unit, status, reg});
}

void RunController::processResult(const RESULT& result, StepOutcome& outcome)
{
	if (result.WB == OK || result.WB == HALTED) stats_.countInstruction();
	if (!config_.delay_slot && result.ID == BRANCH_TAKEN_STALL)
	{
		stats_.countBranchTakenStall();
		outcome.events.push_back(
			SimulationEvent{SimulationEventKind::BranchTakenStall});
	}
	if (result.ID == BRANCH_MISPREDICTED_STALL)
	{
		stats_.countBranchMispredictionStall();
		outcome.events.push_back(
			SimulationEvent{SimulationEventKind::BranchMispredictionStall});
	}

	if (result.MEM == LOADS || result.MEM == DATA_ERR) stats_.countLoad();
	if (result.MEM == STORES) stats_.countStore();

	checkStalls(result.ID, PipelineUnit::Id, result.idrr, outcome);
	checkStalls(result.EX, PipelineUnit::Ex, result.exrr, outcome);
	checkStalls(result.ADDER[0], PipelineUnit::Add, result.addrr, outcome);
	checkStalls(result.MULTIPLIER[0], PipelineUnit::Mul, result.mulrr, outcome);
	checkStalls(result.DIVIDER, PipelineUnit::Div, result.divrr, outcome);
	checkStalls(result.MEM, PipelineUnit::Mem, result.memrr, outcome);

	if (result.MEM != RAW)
	{
		// WinMIPS64 oficial no cuenta los STALLED de ID como estructurales:
		// son backpressure de un atasco de datos en EX/MEM.
		if (result.EX == STALLED)
		{
			stats_.countStructuralStall();
			outcome.events.push_back(
				SimulationEvent{SimulationEventKind::StructuralStall, PipelineUnit::Ex});
		}
		if (result.DIVIDER == STALLED)
		{
			stats_.countStructuralStall();
			outcome.events.push_back(
				SimulationEvent{SimulationEventKind::StructuralStall, PipelineUnit::Div});
		}
		if (result.MULTIPLIER[mulLatency_ - 1] == STALLED)
		{
			stats_.countStructuralStall();
			outcome.events.push_back(
				SimulationEvent{SimulationEventKind::StructuralStall, PipelineUnit::Mul});
		}
		if (result.ADDER[addLatency_ - 1] == STALLED)
		{
			stats_.countStructuralStall();
			outcome.events.push_back(
				SimulationEvent{SimulationEventKind::StructuralStall, PipelineUnit::Add});
		}
	}
	if (result.IF == NO_SUCH_CODE_MEMORY)
	{
		outcome.events.push_back(
			SimulationEvent{SimulationEventKind::NoSuchCodeMemory});
		cpu_.status = ProcessorStatus::Halted;
	}
	if (result.EX == INTEGER_OVERFLOW)
		outcome.events.push_back(
			SimulationEvent{SimulationEventKind::IntegerOverflow});
	if (result.DIVIDER == DIVIDE_BY_ZERO)
		outcome.events.push_back(
			SimulationEvent{SimulationEventKind::DivideByZero});
	if (result.MEM == DATA_ERR)
		outcome.events.push_back(
			SimulationEvent{SimulationEventKind::UninitializedMemory});
	if (result.MEM == NO_SUCH_DATA_MEMORY)
		outcome.events.push_back(
			SimulationEvent{SimulationEventKind::NoSuchDataMemory});
	if (result.MEM == DATA_MISALIGNED)
		outcome.events.push_back(
			SimulationEvent{SimulationEventKind::MisalignedMemory});
}

} // namespace qtmips64
