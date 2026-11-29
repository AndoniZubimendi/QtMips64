// QtMips64 - port portable a Qt6 de WinMIPS64.
#pragma once

#include "event_log.h"
#include "history.h"
#include "pipeline_engine.h"
#include "simulation_stats.h"
#include "step_outcome.h"

namespace qtmips64 {

class Terminal;

// Owns the per-cycle execution state: simulation counters, history, the
// running flag and the result-to-event translation.  The hardware itself
// (processor, pipeline, engine and terminal) is owned by Simulator/Machine.
class RunController
{
public:
	RunController(processor& cpu, pipeline& pipe, PipelineEngine& engine,
	              Terminal& terminal);

	void configure(const PipelineConfig& config, int addLatency, int mulLatency);

	void resetSession();

	StepOutcome step();
	StepOutcome stepMulti(int count);

	SimulationStats& stats() { return stats_; }
	const SimulationStats& stats() const { return stats_; }

	History& history() { return history_; }
	const History& history() const { return history_; }

	EventLog& eventLog() { return eventLog_; }
	const EventLog& eventLog() const { return eventLog_; }

	bool simulationRunning() const { return simulationRunning_; }
	void setSimulationRunning(bool value) { simulationRunning_ = value; }

private:
	StepOutcome oneCycle();
	WORD32 eventAddress(PipelineUnit unit) const;
	void processResult(const RESULT& result, StepOutcome& outcome);
	void checkStalls(PipelineStatus status, PipelineUnit unit, int reg, StepOutcome& outcome);

	processor& cpu_;
	pipeline& pipe_;
	PipelineEngine& engine_;
	Terminal& terminal_;

	PipelineConfig config_;
	int addLatency_ = 4;
	int mulLatency_ = 7;

	SimulationStats stats_;
	History history_;
	EventLog eventLog_;
	bool simulationRunning_ = false;
};

} // namespace qtmips64
