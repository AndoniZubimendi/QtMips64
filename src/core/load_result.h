// QtMips64 - port portable a Qt6 de WinMIPS64.
#pragma once

#include <cstdint>

namespace qtmips64 {

// Result of loading and assembling a source file.
enum class LoadResult : std::uint8_t
{
	Success,
	CannotOpen,
	FirstPassError,
	SecondPassError
};

} // namespace qtmips64
