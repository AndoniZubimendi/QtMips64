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


inline QColor pipelineColorForAddress(const Simulator* sim, const WORD32 address)
{
	if (!sim) return Qt::white;
	QColor background = Qt::white;
	if (!sim->halted() && address == sim->cpu().PC)
		background = mipsColor(MIPS_YELLOW);
	if (sim->pipe().if_id.active && address == sim->pipe().if_id.IR)
		background = mipsColor(MIPS_CYAN);
	if (sim->pipe().integer.active && address == sim->pipe().integer.IR)
		background = mipsColor(MIPS_RED);
	if (sim->pipe().ex_mem.active && address == sim->pipe().ex_mem.IR)
		background = mipsColor(MIPS_GREEN);
	if (sim->pipe().mem_wb.active && address == sim->pipe().mem_wb.IR)
		background = mipsColor(MIPS_MAGENTA);
	for (int j = 0; j < static_cast<int>(sim->addLatency()) && j < 10; ++j)
		if (sim->pipe().a[j].active && address == sim->pipe().a[j].IR)
			background = mipsColor(MIPS_DGREEN);
	for (int j = 0; j < static_cast<int>(sim->mulLatency()) && j < 10; ++j)
		if (sim->pipe().m[j].active && address == sim->pipe().m[j].IR)
			background = mipsColor(MIPS_DCYAN);
	if (sim->pipe().div.active && address == sim->pipe().div.IR)
		background = mipsColor(MIPS_DYELLOW);
	return background;
}

} // namespace qtmips64
