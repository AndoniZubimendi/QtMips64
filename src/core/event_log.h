// QtMips64 - port portable a Qt6 de WinMIPS64.
#pragma once

#include "step_outcome.h"

#include <cstddef>
#include <deque>

namespace qtmips64 {

// One event with the cycle in which it was observed.
struct LoggedEvent
{
	unsigned cycle = 0;
	WORD32 address = 0;
	SimulationEvent event;
};

// Bounded event history.  It grows during execution and is reset together with
// the simulation session.  A cap keeps long-running programs under control.
class EventLog
{
public:
	static constexpr std::size_t MaxEntries = 5000;

	void reset() { entries_.clear(); }
	void add(unsigned cycle, const SimulationEvent& event, WORD32 address = 0);
	void truncateAfter(unsigned cycle);

	bool empty() const { return entries_.empty(); }
	std::size_t size() const { return entries_.size(); }
	const std::deque<LoggedEvent>& entries() const { return entries_; }

private:
	std::deque<LoggedEvent> entries_;
};

} // namespace qtmips64
