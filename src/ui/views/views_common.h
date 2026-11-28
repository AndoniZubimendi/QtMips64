// QtMips64 - port portable a Qt6 de WinMIPS64.
#pragma once

#include "simulator.h"
#include "ui_utils.h"

#include <QColor>
#include <QString>

#include <cstdio>

namespace qtmips64 {

inline QString word64ToHex(WORD64 value)
{
	char buffer[32];
	snprintf(buffer, sizeof(buffer), "%016llx",
	         static_cast<unsigned long long>(value));
	return QString::fromLatin1(buffer);
}

inline QString word32ToHex(WORD32 value)
{
	char buffer[16];
	snprintf(buffer, sizeof(buffer), "%08x", static_cast<unsigned>(value));
	return QString::fromLatin1(buffer);
}

inline QString doubleToText(double value)
{
	char buffer[64];
	snprintf(buffer, sizeof(buffer), "%016.8lf", value);
	return QString::fromLatin1(buffer);
}

inline QString addressToHex(WORD32 address, unsigned memorySize)
{
	int addressBits = bits(static_cast<int>(memorySize));
	int bytes = (addressBits + 7) / 8;
	if (bytes <= 0) bytes = 1;
	QString text = QString::number(address, 16);
	return text.rightJustified(bytes * 2, QLatin1Char('0'));
}

inline QColor sourceColor(SIGNED32 source, bool fp)
{
	if (source == FROM_ID) return mipsColor(MIPS_CYAN);
	if (source == FROM_EX) return mipsColor(MIPS_RED);
	if (source == FROM_MEM) return mipsColor(MIPS_GREEN);
	if (fp)
	{
		if (source == FROM_ADD) return mipsColor(MIPS_DGREEN);
		if (source == FROM_MUL) return mipsColor(MIPS_DCYAN);
		if (source == FROM_DIV) return mipsColor(MIPS_DYELLOW);
	}
	if (source <= NOT_AVAILABLE) return mipsColor(MIPS_GREY);
	return Qt::black;
}

inline QString mnemonicAt(Simulator* sim, WORD32 address)
{
	unsigned index = address / 4;
	if (index < sim->mnemonic().size())
		return fromUtf8(sim->mnemonic()[index]);
	return QString();
}

} // namespace qtmips64
