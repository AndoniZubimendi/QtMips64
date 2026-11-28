// QtMips64 - port portable a Qt6 de WinMIPS64.
#pragma once

#include "types.h"

#include <QColor>
#include <QFont>
#include <QFontDatabase>
#include <QString>

namespace qtmips64 {

inline QFont monospaceFont(int pointSize = 10)
{
	QFont font = QFontDatabase::systemFont(QFontDatabase::FixedFont);
	font.setPointSize(pointSize);
	font.setStyleHint(QFont::TypeWriter);
	return font;
}

inline QFont uiFont(int pointSize = 9)
{
	QFont font = QFontDatabase::systemFont(QFontDatabase::GeneralFont);
	font.setPointSize(pointSize);
	return font;
}

inline QColor mipsColor(WORD32 color)
{
	return QColor::fromRgb((color >> 16) & 0xff,
	                       (color >> 8) & 0xff,
	                       color & 0xff);
}

inline QString fromUtf8(const std::string& text)
{
	const QByteArray bytes(text.data(), static_cast<int>(text.size()));
	QString result = QString::fromUtf8(bytes);
	if (result.contains(QChar::ReplacementCharacter))
	{
#ifdef Q_OS_WIN
		result = QString::fromLocal8Bit(bytes);
#else
		result = QString::fromLatin1(bytes);
#endif
	}
	return result;
}

} // namespace qtmips64
