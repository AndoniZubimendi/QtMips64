// QtMips64 - port portable a Qt6 de WinMIPS64.
#include "memory.h"

#include <algorithm>

namespace qtmips64 {

void Memory::resize(const std::size_t codeSize, const std::size_t dataSize)
{
	code_.assign(codeSize, 0);
	codeStats_.assign(codeSize, 0);
	data_.assign(dataSize, 0);
	dataStats_.assign(dataSize, 0);
	screen_.assign(GBYTES, MIPS_WHITE);
}

void Memory::resize(const std::size_t codeSize, const std::size_t dataSize,
                    processor& cpu)
{
	resize(codeSize, dataSize);
	bind(cpu);
}

void Memory::bind(processor& cpu)
{
	cpu.code = code_;
	cpu.cstat = codeStats_;
	cpu.data = data_;
	cpu.dstat = dataStats_;
}

void Memory::resetCode()
{
	std::ranges::fill(code_, static_cast<BYTE>(0));
}

void Memory::resetCodeStats()
{
	std::ranges::fill(codeStats_, static_cast<BYTE>(0));
}

void Memory::resetData()
{
	std::ranges::fill(data_, static_cast<BYTE>(0));
}

void Memory::resetDataStats()
{
	std::ranges::fill(dataStats_, static_cast<BYTE>(0));
}

void Memory::resetScreen()
{
	std::ranges::fill(screen_, MIPS_WHITE);
}

} // namespace qtmips64
