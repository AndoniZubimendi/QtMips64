// QtMips64 - port portable a Qt6 de WinMIPS64.
#pragma once

namespace qtmips64 {

// Writes "R<n>=  " or "$name=  " into buffer (at least 10 bytes).
// Returns buffer for convenience.
char* registerName(int regnum, char* buffer, bool registerAsNumber);

} // namespace qtmips64
