// QtMips64 - port portable a Qt6 de WinMIPS64.
#include "event_log.h"

namespace qtmips64 {

void EventLog::add(const unsigned cycle, const SimulationEvent& event, const WORD32 address)
{
	entries_.push_back(LoggedEvent{cycle, address, event});
	while (entries_.size() > MaxEntries)
		entries_.pop_front();
}

void EventLog::truncateAfter(const unsigned cycle)
{
	while (!entries_.empty() && entries_.back().cycle > cycle)
		entries_.pop_back();
}

} // namespace qtmips64
