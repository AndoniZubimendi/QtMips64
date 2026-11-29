// QtMips64 - port portable a Qt6 de WinMIPS64.
#pragma once

#include "types.h"

#include <string>

namespace qtmips64 {

// Returns a copy of a cycle result with the generic STALLED backpressure
// converted to STRUCTURAL for the cycles chart.  The input is not modified.
RESULT normalizeForHistory(const pipeline& pipe, const RESULT& result);

// Per-instruction timeline shown by the cycles/instructions views.  It owns
// the fixed-size record array and advances it once per simulated cycle.
class History
{
public:
	static constexpr unsigned MaxEntries = HistoryEntryLimit;
	static constexpr unsigned MaxCycles = HistoryCycleLimit;

	History() { reset(); }

	void reset();

	void update(const pipeline& pipe, const processor& cpu, const RESULT& result,
	            unsigned cycles);

	unsigned entries() const { return entries_; }
	void setEntries(unsigned entries) { entries_ = entries < 1 ? 1 : entries; }

	const record& operator[](const unsigned index) const { return history_[index]; }
	record& operator[](const unsigned index) { return history_[index]; }

private:
	std::array<record, MaxEntries> history_{};
	WORD32 entries_ = 1;
};

// Returns the text shown in one cell of the cycles chart for a history entry.
// Visible data hazards (RAW/WAW/WAR/structural) move the stage label to the
// end of the run, followed by the hazard cells.  Branch stalls are shown as
// BTS/BMS after the stage label.  Generic STALLED backpressure is not shown.
std::string cycleCellLabel(const record& history, int index);

// Maps a 1-based cycle shown in the chart to an index inside record::status.
// Returns -1 when that cycle is outside the record.
int historyIndexForDisplayCycle(const record& history, unsigned cycle);

// Number of history rows that already have their first visible cycle.
// Rows created for future instructions are not counted.
unsigned historyVisibleEntries(const History& history, unsigned cycles);

} // namespace qtmips64
