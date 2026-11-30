// QtMips64 - port portable a Qt6 de WinMIPS64.
#include "simulator.h"

namespace qtmips64 {

void Simulator::refreshTerminalMetrics()
{
	machine_.terminal().refreshMetrics();
}

bool Simulator::inputChar(const unsigned int nChar)
{
	const auto result = machine_.terminal().inputChar(nChar, restart_);
	if (result.consumed)
	{
		restart_ = false;
		statusText_ = "Ready";
	}
	return result.resume;
}

} // namespace qtmips64
