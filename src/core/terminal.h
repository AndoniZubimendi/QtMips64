// QtMips64 - port portable a Qt6 de WinMIPS64.
#pragma once

#include "types.h"

#include <string>

namespace qtmips64 {

// Dumb-terminal and memory-mapped I/O support.  The terminal text, keyboard
// mode and graphics screen still live in processor; this class owns the
// pending keyboard input line and the terminal protocol handling.
class Terminal
{
public:
	struct InputResult
	{
		bool consumed = false;
		bool resume = false;
	};

	int update(processor& cpu);
	void refreshMetrics(processor& cpu);
	InputResult inputChar(processor& cpu, unsigned int nChar, bool restart);

	void resetInput() { inputLine_.clear(); }

private:
	std::string inputLine_;
};

} // namespace qtmips64
