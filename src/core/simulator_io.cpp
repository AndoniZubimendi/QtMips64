// QtMips64 - port portable a Qt6 de WinMIPS64.
#include "simulator.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <istream>
#include <string>

namespace qtmips64 {

int Simulator::update_io(processor* cpuarg)
{
	WORD32 func = loadRaw<WORD32>(&cpuarg->mm[0]);
	int i, x, y, nlines, ncols, status = 0;

	if (!func) return status;

	char txt[64];
	DOUBLE64 fp;
	fp.u = loadRaw<WORD64>(&cpuarg->mm[8]);

	switch (func)
	{
	case static_cast<WORD32>(1):
		snprintf(txt, sizeof(txt), "%llu\n", static_cast<unsigned long long>(fp.u));
		cpuarg->Terminal += txt;
		break;
	case static_cast<WORD32>(2):
		snprintf(txt, sizeof(txt), "%lld\n", static_cast<long long>(fp.s));
		cpuarg->Terminal += txt;
		break;
	case static_cast<WORD32>(3):
		snprintf(txt, sizeof(txt), "%lf\n", fp.d);
		cpuarg->Terminal += txt;
		break;
	case static_cast<WORD32>(4):
		if (fp.u < cpuarg->datasize)
		{
			WORD64 max = cpuarg->datasize - fp.u;
			const char* p = reinterpret_cast<const char*>(&cpuarg->data[fp.u]);
			WORD64 n = 0;
			while (n < max && p[n] != 0) n++;
			cpuarg->Terminal.append(p, static_cast<size_t>(n));
		}
		break;

	case static_cast<WORD32>(5):
		y = static_cast<int>((fp.u >> 32) & 255);
		x = static_cast<int>((fp.u >> 40) & 255);
		cpuarg->drawit = TRUE;
		if (x < GSXY && y < GSXY)
			cpuarg->screen[GSXY * y + x] = static_cast<WORD32>(fp.u);
		break;
	case static_cast<WORD32>(6):
		cpuarg->Terminal.clear();
		cpuarg->nlines = 0;
		break;
	case static_cast<WORD32>(7):
		for (i = 0; i < GBYTES; i++) cpuarg->screen[i] = MIPS_WHITE;
		cpuarg->drawit = FALSE;
		break;
	case static_cast<WORD32>(8):
		cpuarg->keyboard = 1;
		status = 1;
		break;
	case static_cast<WORD32>(9):
		cpuarg->keyboard = 2;
		status = 1;
		break;
	default:
		break;
	}

	nlines = 0;
	ncols = 0;
	for (i = 0; i < static_cast<int>(cpuarg->Terminal.size()); i++)
	{
		if (cpuarg->Terminal[static_cast<size_t>(i)] == '\n')
		{
			nlines++;
			ncols = 0;
		}
		else
			ncols++;
	}
	cpuarg->nlines = static_cast<WORD32>(nlines);
	cpuarg->ncols = static_cast<WORD32>(ncols);

	storeRaw<WORD32>(&cpuarg->mm[0], WORD32(0));
	return status;
}

void Simulator::refreshTerminalMetrics()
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

bool Simulator::inputChar(unsigned int nChar)
{
	if (cpu.keyboard == 2)
	{
		cpu.mm[8] = static_cast<BYTE>(nChar);
		cpu.keyboard = 0;
		statusText = "Listo";
		bool resume = restart;
		restart = false;
		return resume;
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
			refreshTerminalMetrics();
			statusText = "Listo";
			bool resume = restart;
			restart = false;
			return resume;
		}

		if (nChar == 8)
		{
			if (!inputLine_.empty())
			{
				inputLine_.pop_back();
				if (!cpu.Terminal.empty()) cpu.Terminal.pop_back();
				refreshTerminalMetrics();
			}
			return false;
		}

		if (nChar >= 32 && nChar < 256)
		{
			inputLine_ += static_cast<char>(nChar);
			cpu.Terminal += static_cast<char>(nChar);
			refreshTerminalMetrics();
		}
		return false;
	}

	return false;
}


} // namespace qtmips64
