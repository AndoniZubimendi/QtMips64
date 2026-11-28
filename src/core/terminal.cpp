// QtMips64 - port portable a Qt6 de WinMIPS64.
#include "terminal.h"

#include "utils.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace qtmips64 {

int Terminal::update(processor& cpu)
{
	WORD32 func = loadRaw<WORD32>(&cpu.mm[0]);
	int i, x, y, nlines, ncols, status = 0;

	if (!func) return status;

	char txt[64];
	DOUBLE64 fp;
	fp.u = loadRaw<WORD64>(&cpu.mm[8]);

	switch (func)
	{
	case static_cast<WORD32>(1):
		snprintf(txt, sizeof(txt), "%llu\n", static_cast<unsigned long long>(fp.u));
		cpu.Terminal += txt;
		break;
	case static_cast<WORD32>(2):
		snprintf(txt, sizeof(txt), "%lld\n", static_cast<long long>(fp.s));
		cpu.Terminal += txt;
		break;
	case static_cast<WORD32>(3):
		snprintf(txt, sizeof(txt), "%lf\n", fp.d);
		cpu.Terminal += txt;
		break;
	case static_cast<WORD32>(4):
		if (fp.u < cpu.datasize)
		{
			WORD64 max = cpu.datasize - fp.u;
			const char* p = reinterpret_cast<const char*>(&cpu.data[fp.u]);
			WORD64 n = 0;
			while (n < max && p[n] != 0) n++;
			cpu.Terminal.append(p, static_cast<size_t>(n));
		}
		break;

	case static_cast<WORD32>(5):
		y = static_cast<int>((fp.u >> 32) & 255);
		x = static_cast<int>((fp.u >> 40) & 255);
		cpu.drawit = TRUE;
		if (x < GSXY && y < GSXY)
			cpu.screen[GSXY * y + x] = static_cast<WORD32>(fp.u);
		break;
	case static_cast<WORD32>(6):
		cpu.Terminal.clear();
		cpu.nlines = 0;
		break;
	case static_cast<WORD32>(7):
		for (i = 0; i < GBYTES; i++) cpu.screen[i] = MIPS_WHITE;
		cpu.drawit = FALSE;
		break;
	case static_cast<WORD32>(8):
		cpu.keyboard = 1;
		status = 1;
		break;
	case static_cast<WORD32>(9):
		cpu.keyboard = 2;
		status = 1;
		break;
	default:
		break;
	}

	nlines = 0;
	ncols = 0;
	for (i = 0; i < static_cast<int>(cpu.Terminal.size()); i++)
	{
		if (cpu.Terminal[static_cast<size_t>(i)] == '\n')
		{
			nlines++;
			ncols = 0;
		}
		else
			ncols++;
	}
	cpu.nlines = static_cast<WORD32>(nlines);
	cpu.ncols = static_cast<WORD32>(ncols);

	storeRaw<WORD32>(&cpu.mm[0], WORD32(0));
	return status;
}

void Terminal::refreshMetrics(processor& cpu)
{
	int nlines = 0;
	int ncols = 0;
	for (char c : cpu.Terminal)
	{
		if (c == '\n')
		{
			nlines++;
			ncols = 0;
		}
		else
			ncols++;
	}
	cpu.nlines = static_cast<WORD32>(nlines);
	cpu.ncols = static_cast<WORD32>(ncols);
}

Terminal::InputResult Terminal::inputChar(processor& cpu, unsigned int nChar, bool restart)
{
	if (cpu.keyboard == 2)
	{
		cpu.mm[8] = static_cast<BYTE>(nChar);
		cpu.keyboard = 0;
		return {true, restart};
	}

	if (cpu.keyboard == 1)
	{
		if (nChar == 13)
		{
			DOUBLE64 number;
			if (inputLine_.find('.') != std::string::npos)
				number.d = atof(inputLine_.c_str());
			else
				number.s = static_cast<SIGNED64>(strtoint64(
					const_cast<const char*>(inputLine_.c_str()), nullptr, 10));
			storeRaw<WORD64>(&cpu.mm[8], number.u);
			inputLine_.clear();
			cpu.Terminal += '\n';
			cpu.keyboard = 0;
			refreshMetrics(cpu);
			return {true, restart};
		}

		if (nChar == 8)
		{
			if (!inputLine_.empty())
			{
				inputLine_.pop_back();
				if (!cpu.Terminal.empty()) cpu.Terminal.pop_back();
				refreshMetrics(cpu);
			}
			return {false, false};
		}

		if (nChar >= 32 && nChar < 256)
		{
			inputLine_ += static_cast<char>(nChar);
			cpu.Terminal += static_cast<char>(nChar);
			refreshMetrics(cpu);
		}
		return {false, false};
	}

	return {false, false};
}



} // namespace qtmips64
