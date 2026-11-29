// QtMips64 - port portable a Qt6 de WinMIPS64.
#pragma once

#include "types.h"

#include <array>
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

	struct Snapshot
	{
		std::string text;
		std::string inputLine;
		std::array<BYTE, MmioSize> mm{};
		WORD32 keyboard = 0;
		WORD32 nlines = 0;
		WORD32 ncols = 0;
		bool drawit = false;
	};

	explicit Terminal(Memory& memory);

	int update();
	void refreshMetrics();
	InputResult inputChar(unsigned int nChar, bool restart);
	void reset();

	Snapshot snapshot() const;
	void restore(const Snapshot& snapshot);

	bool waitingForInput() const { return keyboard_ != 0; }

	const std::string& text() const { return text_; }
	WORD32 keyboard() const { return keyboard_; }
	WORD32 nlines() const { return nlines_; }
	WORD32 ncols() const { return ncols_; }
	bool drawit() const { return drawit_; }
	std::span<const WORD32> screen() const;

	std::span<BYTE> mmio() { return mm_; }
	std::span<const BYTE> mmio() const { return mm_; }

private:
	Memory& memory_;

	std::string text_;
	std::string inputLine_;
	std::array<BYTE, MmioSize> mm_{};
	WORD32 keyboard_ = 0;
	WORD32 nlines_ = 0;
	WORD32 ncols_ = 0;
	bool drawit_ = false;
};

} // namespace qtmips64
