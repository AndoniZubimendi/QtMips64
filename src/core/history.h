// QtMips64 - port portable a Qt6 de WinMIPS64.
#pragma once

#include "types.h"

#include <string>

namespace qtmips64 {

// Per-instruction timeline shown by the cycles/instructions views.  It owns
// the fixed-size record array and advances it once per simulated cycle.
class History
{
public:
	static constexpr unsigned MaxEntries = 50;
	static constexpr unsigned MaxCycles = 500;

	History() { reset(); }

	void reset();

	void update(const pipeline& pipe, const processor& cpu, RESULT& result,
	            unsigned cycles);

	unsigned entries() const { return entries_; }
	unsigned offset() const { return offset_; }

	const record& operator[](const unsigned index) const { return history_[index]; }
	record& operator[](const unsigned index) { return history_[index]; }

private:
	record history_[MaxEntries]{};
	WORD32 entries_ = 1;
	WORD32 offset_ = 0;
};

// Returns the text shown in one cell of the cycles chart for a history entry.
// Visible data hazards (RAW/WAW/WAR/structural) move the stage label to the
// end of the run, followed by the hazard cells.  Branch stalls are shown as
// BTS/BMS after the stage label.  Generic STALLED backpressure is not shown.
std::string cycleCellLabel(const record& history, int index);

} // namespace qtmips64
