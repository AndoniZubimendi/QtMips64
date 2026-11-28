// QtMips64 - port portable a Qt6 de WinMIPS64.
#include "simulation_stats.h"

namespace qtmips64 {

bool SimulationStats::countDataHazard(const PipelineStatus status)
{
	switch (status)
	{
	case PipelineStatus::Raw: ++raw_stalls; return true;
	case PipelineStatus::Waw: ++waw_stalls; return true;
	case PipelineStatus::War: ++war_stalls; return true;
	default: return false;
	}
}

} // namespace qtmips64
