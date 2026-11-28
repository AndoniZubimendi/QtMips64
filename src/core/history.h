// QtMips64 - port portable a Qt6 de WinMIPS64.
#pragma once

#include "types.h"

#include <string>

// Returns the text shown in one cell of the cycles chart for a history entry.
// The stage label is shown at the beginning of each stage/substage run, as in
// the reference implementation.  Visible hazards (RAW/WAW/WAR/structural) are
// shown in the following cells.  Generic STALLED backpressure is not displayed:
// an instruction waiting in IF for ID to unblock is not stalling in IF.
std::string cycleCellLabel(const record& history, int index);
