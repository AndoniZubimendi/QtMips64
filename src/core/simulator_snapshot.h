// QtMips64 - port portable a Qt6 de WinMIPS64.
#pragma once

#include "simulation_stats.h"
#include "terminal.h"
#include "types.h"

#include <string>
#include <vector>

namespace qtmips64 {

// Complete mutable state needed to restore the simulator at a cycle boundary.
// The history array is intentionally not copied: only its visible entry count
// is stored, because past entries are immutable and future ones are rewritten.
struct SimulatorSnapshot
{
	processor cpu;
	pipeline pipe;
	std::vector<BYTE> code;
	std::vector<BYTE> codeStats;
	std::vector<BYTE> data;
	std::vector<BYTE> dataStats;
	std::vector<WORD32> screen;
	Terminal::Snapshot terminal;
	SimulationStats stats;
	unsigned historyEntries = 1;
	std::string statusText;
	bool restart = false;
};

} // namespace qtmips64
