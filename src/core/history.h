// QtMips64 - port portable a Qt6 de WinMIPS64.
#pragma once

#include "types.h"

#include <string>

namespace qtmips64 {

// Returns the text shown in one cell of the cycles chart for a history entry.
// Visible data hazards (RAW/WAW/WAR/structural) move the stage label to the
// end of the run, followed by the hazard cells.  Branch stalls are shown as
// BTS/BMS after the stage label.  Generic STALLED backpressure is not shown.
std::string cycleCellLabel(const record& history, int index);

} // namespace qtmips64
