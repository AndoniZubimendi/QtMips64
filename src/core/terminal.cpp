// QtMips64 - port portable a Qt6 de WinMIPS64.
#include "terminal.h"

#include "memory.h"
#include "parser.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace qtmips64 {

Terminal::Terminal(Memory& memory)
	: memory_(memory)
{
}

int Terminal::update()
{
	const auto func = loadRaw<WORD32>(&mm_[0]);
	int x, y, status = 0;

	if (!func) return status;

	char txt[64];
	DOUBLE64 fp;
	fp.u = loadRaw<WORD64>(&mm_[8]);

	switch (func)
	{
	case static_cast<WORD32>(1):
		snprintf(txt, sizeof(txt), "%llu\n", static_cast<unsigned long long>(fp.u));
		text_ += txt;
		break;
	case static_cast<WORD32>(2):
		snprintf(txt, sizeof(txt), "%lld\n", static_cast<long long>(fp.s));
		text_ += txt;
		break;
	case static_cast<WORD32>(3):
		snprintf(txt, sizeof(txt), "%lf\n", fp.d);
		text_ += txt;
		break;
	case static_cast<WORD32>(4):
	{
		const auto data = memory_.data();
		if (fp.u < data.size())
		{
			const std::size_t max = data.size() - static_cast<std::size_t>(fp.u);
			const auto p = reinterpret_cast<const char*>(data.data() + fp.u);
			std::size_t n = 0;
			while (n < max && p[n] != 0) n++;
			text_.append(p, n);
		}
		break;
	}

	case static_cast<WORD32>(5):
		y = static_cast<int>((fp.u >> 32) & 255);
		x = static_cast<int>((fp.u >> 40) & 255);
		drawit_ = true;
		if (x < GSXY && y < GSXY)
		{
			auto screen = memory_.screen();
			screen[GSXY * y + x] = static_cast<WORD32>(fp.u);
		}
		break;
	case static_cast<WORD32>(6):
		text_.clear();
		nlines_ = 0;
		break;
	case static_cast<WORD32>(7):
	{
		int i;
		auto screen = memory_.screen();
		for (i = 0; i < GBYTES; i++) screen[i] = MIPS_WHITE;
		drawit_ = false;
		break;
	}
	case static_cast<WORD32>(8):
		keyboard_ = 1;
		status = 1;
		break;
	case static_cast<WORD32>(9):
		keyboard_ = 2;
		status = 1;
		break;
	default:
		break;
	}

	refreshMetrics();
	storeRaw<WORD32>(&mm_[0], WORD32(0));
	return status;
}

void Terminal::refreshMetrics()
{
	int nlines = 0;
	int ncols = 0;
	for (const char c : text_)
	{
		if (c == '\n')
		{
			nlines++;
			ncols = 0;
		}
		else
			ncols++;
	}
	nlines_ = static_cast<WORD32>(nlines);
	ncols_ = static_cast<WORD32>(ncols);
}

Terminal::InputResult Terminal::inputChar(const unsigned int nChar, const bool restart)
{
	if (keyboard_ == 2)
	{
		mm_[8] = static_cast<BYTE>(nChar);
		keyboard_ = 0;
		return {true, restart};
	}

	if (keyboard_ == 1)
	{
		if (nChar == 13)
		{
			DOUBLE64 number;
			if (inputLine_.find('.') != std::string::npos)
				number.d = atof(inputLine_.c_str());
			else
				number.s = static_cast<SIGNED64>(strtoint64(
					const_cast<const char*>(inputLine_.c_str()), nullptr, 10));
			storeRaw<WORD64>(&mm_[8], number.u);
			inputLine_.clear();
			text_ += '\n';
			keyboard_ = 0;
			refreshMetrics();
			return {true, restart};
		}

		if (nChar == 8)
		{
			if (!inputLine_.empty())
			{
				inputLine_.pop_back();
				if (!text_.empty()) text_.pop_back();
				refreshMetrics();
			}
			return {false, false};
		}

		if (nChar >= 32 && nChar < 256)
		{
			inputLine_ += static_cast<char>(nChar);
			text_ += static_cast<char>(nChar);
			refreshMetrics();
		}
		return {false, false};
	}

	return {false, false};
}

Terminal::Snapshot Terminal::snapshot() const
{
	Snapshot result;
	result.text = text_;
	result.inputLine = inputLine_;
	result.mm = mm_;
	result.keyboard = keyboard_;
	result.nlines = nlines_;
	result.ncols = ncols_;
	result.drawit = drawit_;
	return result;
}

void Terminal::restore(const Snapshot& snapshot)
{
	text_ = snapshot.text;
	inputLine_ = snapshot.inputLine;
	mm_ = snapshot.mm;
	keyboard_ = snapshot.keyboard;
	nlines_ = snapshot.nlines;
	ncols_ = snapshot.ncols;
	drawit_ = snapshot.drawit;
}

void Terminal::reset()
{
	text_.clear();
	inputLine_.clear();
	for (auto& byte : mm_)
		byte = 0;
	keyboard_ = 0;
	nlines_ = 0;
	ncols_ = 0;
	drawit_ = false;
	memory_.resetScreen();
}

std::span<const WORD32> Terminal::screen() const
{
	return memory_.screen();
}

} // namespace qtmips64
