// QtMips64 - port portable a Qt6 de WinMIPS64.
#include "memory.h"

#include <algorithm>

namespace qtmips64 {

void Memory::resize(std::size_t codeSize, std::size_t dataSize)
{
	code_.assign(codeSize, 0);
	codeStats_.assign(codeSize, 0);
	data_.assign(dataSize, 0);
	dataStats_.assign(dataSize, 0);
	screen_.assign(GBYTES, MIPS_WHITE);
}

void Memory::resetCode()
{
	std::fill(code_.begin(), code_.end(), BYTE(0));
}

void Memory::resetCodeStats()
{
	std::fill(codeStats_.begin(), codeStats_.end(), BYTE(0));
}

void Memory::resetData()
{
	std::fill(data_.begin(), data_.end(), BYTE(0));
}

void Memory::resetDataStats()
{
	std::fill(dataStats_.begin(), dataStats_.end(), BYTE(0));
}

void Memory::resetScreen()
{
	std::fill(screen_.begin(), screen_.end(), MIPS_WHITE);
}

} // namespace qtmips64
