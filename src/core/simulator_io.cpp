// QtMips64 - port portable a Qt6 de WinMIPS64.
#include "simulator.h"

namespace qtmips64 {

void Simulator::refreshTerminalMetrics()
{
	terminal_.refreshMetrics(cpu);
}

bool Simulator::inputChar(unsigned int nChar)
{
	const auto result = terminal_.inputChar(cpu, nChar, restart);
	if (result.consumed)
	{
		restart = false;
		statusText = "Listo";
	}
	return result.resume;
}

} // namespace qtmips64
