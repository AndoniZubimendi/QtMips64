// QtMips64 - port portable a Qt6 de WinMIPS64.
#pragma once

#include "simulator.h"
#include "packing.h"
#include "ui_utils.h"

#include <QColor>
#include <QString>

#include <cstdio>

namespace qtmips64 {

inline QString word64ToHex(const WORD64 value)
{
	char buffer[32];
	snprintf(buffer, sizeof(buffer), "%016llx",
	         static_cast<unsigned long long>(value));
	return QString::fromLatin1(buffer);
}

inline QString word32ToHex(const WORD32 value)
{
	char buffer[16];
	snprintf(buffer, sizeof(buffer), "%08x", static_cast<unsigned>(value));
	return QString::fromLatin1(buffer);
}

inline QString doubleToText(const double value)
{
	char buffer[64];
	snprintf(buffer, sizeof(buffer), "%016.8lf", value);
	return QString::fromLatin1(buffer);
}

inline QString addressToHex(const WORD32 address, const unsigned memorySize)
{
	const int addressBits = bits(static_cast<int>(memorySize));
	int bytes = (addressBits + 7) / 8;
	if (bytes <= 0) bytes = 1;
	const auto text = QString::number(address, 16);
	return text.rightJustified(bytes * 2, QLatin1Char('0'));
}

inline QColor sourceColor(const RegisterSource source, const bool fp)
{
	if (source == RegisterSource::Id) return mipsColor(MIPS_CYAN);
	if (source == RegisterSource::Ex) return mipsColor(MIPS_RED);
	if (source == RegisterSource::Mem) return mipsColor(MIPS_GREEN);
	if (fp)
	{
		if (source == RegisterSource::Add) return mipsColor(MIPS_DGREEN);
		if (source == RegisterSource::Mul) return mipsColor(MIPS_DCYAN);
		if (source == RegisterSource::Div) return mipsColor(MIPS_DYELLOW);
	}
	if (source <= RegisterSource::NotAvailable) return mipsColor(MIPS_GREY);
	return Qt::black;
}

inline QString mnemonicAt(const Simulator* sim, const WORD32 address)
{
	unsigned index = address / 4;
	if (index < sim->mnemonic().size())
		return fromUtf8(sim->mnemonic()[index]);
	return QString();
}


inline QColor codeStageColor(const Stage stage)
{
	switch (stage)
	{
	case Stage::Fetch: return mipsColor(MIPS_CYAN);
	case Stage::Decode: return mipsColor(MIPS_RED);
	case Stage::IntEx: return mipsColor(MIPS_RED);
	case Stage::AddEx: return mipsColor(MIPS_DGREEN);
	case Stage::MulEx: return mipsColor(MIPS_DCYAN);
	case Stage::DivEx: return mipsColor(MIPS_DYELLOW);
	case Stage::Memory: return mipsColor(MIPS_GREEN);
	case Stage::WriteBack: return mipsColor(MIPS_MAGENTA);
	default: return Qt::white;
	}
}

inline QColor pipelineColorForAddress(const Simulator* sim, const WORD32 address)
{
	if (!sim) return Qt::white;
	const unsigned cycle = sim->stats().cycles;
	if (cycle == 0)
		return (!sim->halted() && address == sim->cpu().PC)
			? mipsColor(MIPS_YELLOW) : Qt::white;

	const History& history = sim->history();
	for (unsigned i = 0; i < history.entries(); ++i)
	{
		const record& row = history[i];
		if (row.IR != address) continue;
		const int index = historyIndexForDisplayCycle(row, cycle);
		if (index < 0) continue;
		return codeStageColor(row.status[index].stage);
	}
	return Qt::white;
}

} // namespace qtmips64
