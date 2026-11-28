// QtMips64 - port portable a Qt6 de WinMIPS64.
#include "simulation_stats.h"

namespace qtmips64 {

bool SimulationStats::countDataHazard(const int status)
{
	switch (status)
	{
	case RAW: ++raw_stalls; return true;
	case WAW: ++waw_stalls; return true;
	case WAR: ++war_stalls; return true;
	default: return false;
	}
}

} // namespace qtmips64
