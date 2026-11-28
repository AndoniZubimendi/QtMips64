// QtMips64 - port portable a Qt6 de WinMIPS64.
#pragma once

#include "types.h"

namespace qtmips64 {

// Counters accumulated while the pipeline runs.  They live outside Simulator
// so they can be reset and tested without building a whole simulator.
struct SimulationStats
{
	unsigned cycles = 0;
	unsigned instructions = 0;
	unsigned loads = 0;
	unsigned stores = 0;

	unsigned branch_taken_stalls = 0;
	unsigned branch_misprediction_stalls = 0;
	unsigned raw_stalls = 0;
	unsigned waw_stalls = 0;
	unsigned war_stalls = 0;
	unsigned structural_stalls = 0;

	void reset() { *this = SimulationStats{}; }

	void countInstruction() { ++instructions; }
	void countLoad() { ++loads; }
	void countStore() { ++stores; }
	void countBranchTakenStall() { ++branch_taken_stalls; }
	void countBranchMispredictionStall() { ++branch_misprediction_stalls; }
	void countStructuralStall() { ++structural_stalls; }

	// Increments the matching data-hazard counter.  Returns false when the
	// status is not a RAW/WAW/WAR hazard.
	bool countDataHazard(PipelineStatus status);
};

} // namespace qtmips64
