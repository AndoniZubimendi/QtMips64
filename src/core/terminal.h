// QtMips64 - port portable a Qt6 de WinMIPS64.
#pragma once

#include "types.h"

#include <span>
#include <string>

namespace qtmips64 {

class Memory;

// Dumb-terminal and memory-mapped I/O support.  The terminal owns its text,
// keyboard mode, metrics and MMIO registers.  The graphics screen remains in
// Memory (it is memory-mapped state); this class reaches it through the Memory
// reference it receives at construction.
class Terminal
{
public:
	struct InputResult
	{
		bool consumed = false;
		bool resume = false;
	};

	explicit Terminal(Memory& memory);

	int update();
	void refreshMetrics();
	InputResult inputChar(unsigned int nChar, bool restart);
	void reset();

	bool waitingForInput() const { return keyboard_ != 0; }

	const std::string& text() const { return text_; }
	WORD32 keyboard() const { return keyboard_; }
	WORD32 nlines() const { return nlines_; }
	WORD32 ncols() const { return ncols_; }
	bool drawit() const { return drawit_; }
	std::span<const WORD32> screen() const;

	std::span<BYTE> mmio() { return std::span<BYTE>(mm_, sizeof(mm_)); }
	std::span<const BYTE> mmio() const { return std::span<const BYTE>(mm_, sizeof(mm_)); }

private:
	Memory& memory_;

	std::string text_;
	std::string inputLine_;
	BYTE mm_[16]{};
	WORD32 keyboard_ = 0;
	WORD32 nlines_ = 0;
	WORD32 ncols_ = 0;
	bool drawit_ = false;
};

} // namespace qtmips64
