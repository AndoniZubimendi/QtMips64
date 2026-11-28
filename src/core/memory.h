// QtMips64 - port portable a Qt6 de WinMIPS64.
#pragma once

#include "types.h"

#include <cstddef>
#include <span>
#include <vector>

namespace qtmips64 {

// Owns the code/data memories and their status maps.  The processor keeps
// non-owning spans into these buffers, so resize() invalidates them; the
// overload that takes a processor rebinds its spans in one operation.
class Memory
{
public:
	void resize(std::size_t codeSize, std::size_t dataSize);
	void resize(std::size_t codeSize, std::size_t dataSize, processor& cpu);
	void bind(processor& cpu);

	std::span<BYTE> code() { return code_; }
	std::span<BYTE> codeStats() { return codeStats_; }
	std::span<BYTE> data() { return data_; }
	std::span<BYTE> dataStats() { return dataStats_; }
	std::span<WORD32> screen() { return screen_; }

	void resetCode();
	void resetCodeStats();
	void resetData();
	void resetDataStats();
	void resetScreen();

private:
	std::vector<BYTE> code_;
	std::vector<BYTE> codeStats_;
	std::vector<BYTE> data_;
	std::vector<BYTE> dataStats_;
	std::vector<WORD32> screen_;
};

} // namespace qtmips64
