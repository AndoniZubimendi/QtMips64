// QtMips64 - port portable a Qt6 de WinMIPS64.
#pragma once

#include "types.h"

#include <QColor>
#include <QFont>
#include <QFontDatabase>
#include <QString>

#include <filesystem>
#include <string>

namespace qtmips64 {

inline QFont monospaceFont(const int pointSize = 10)
{
	QFont font = QFontDatabase::systemFont(QFontDatabase::FixedFont);
	font.setPointSize(pointSize);
	font.setStyleHint(QFont::TypeWriter);
	return font;
}

inline QFont uiFont(const int pointSize = 9)
{
	QFont font = QFontDatabase::systemFont(QFontDatabase::GeneralFont);
	font.setPointSize(pointSize);
	return font;
}

inline QColor mipsColor(const WORD32 color)
{
	return QColor::fromRgb((color >> 16) & 0xff,
	                       (color >> 8) & 0xff,
	                       color & 0xff);
}

// WinMIPS64 passes Windows COLORREF values to the graphic terminal:
// 0x00BBGGRR, with the red component in the low byte.
inline QColor terminalColor(const WORD32 color)
{
	return QColor::fromRgb(color & 0xff,
	                       (color >> 8) & 0xff,
	                       (color >> 16) & 0xff);
}

inline std::filesystem::path toPath(const QString& text)
{
#ifdef Q_OS_WIN
	return std::filesystem::path(text.toStdWString());
#else
	return std::filesystem::path(text.toStdString());
#endif
}

inline QString fromPath(const std::filesystem::path& path)
{
#ifdef Q_OS_WIN
	return QString::fromStdWString(path.wstring());
#else
	return QString::fromStdString(path.string());
#endif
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
