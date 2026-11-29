// QtMips64 - port portable a Qt6 de WinMIPS64.
#include "views.h"

#include "simulator.h"
#include "ui_utils.h"

#include <QFile>
#include <QRegularExpression>
#include <QSyntaxHighlighter>
#include <QTextCursor>
#include <QTextStream>

namespace qtmips64 {

namespace {

class MipsHighlighter : public QSyntaxHighlighter
{
public:
	explicit MipsHighlighter(QTextDocument* parent)
		: QSyntaxHighlighter(parent)
	{
		commentFormat.setForeground(Qt::darkGreen);
		directiveFormat.setForeground(Qt::darkBlue);
		directiveFormat.setFontWeight(QFont::Bold);
		numberFormat.setForeground(Qt::darkMagenta);
		registerFormat.setForeground(Qt::darkRed);
		stringFormat.setForeground(Qt::darkCyan);
	}

protected:
	void highlightBlock(const QString& text) override
	{
		// Comentarios
		static const QRegularExpression commentRe(QStringLiteral("[#;].*$"));
		auto cit = commentRe.globalMatch(text);
		while (cit.hasNext())
		{
			const auto m = cit.next();
			setFormat(m.capturedStart(), m.capturedLength(), commentFormat);
		}

		// Directivas
		static const QRegularExpression dirRe(QStringLiteral("\\.[A-Za-z]+"));
		auto dit = dirRe.globalMatch(text);
		while (dit.hasNext())
		{
			const auto m = dit.next();
			setFormat(m.capturedStart(), m.capturedLength(), directiveFormat);
		}

		// Registros
		static const QRegularExpression regRe(QStringLiteral("\\b[RF][0-9]+\\b"));
		auto rit = regRe.globalMatch(text);
		while (rit.hasNext())
		{
			const auto m = rit.next();
			setFormat(m.capturedStart(), m.capturedLength(), registerFormat);
		}

		// Números hexadecimales y decimales
		static const QRegularExpression numRe(QStringLiteral("\\b(?:0[xX][0-9A-Fa-f]+|[0-9]+)\\b"));
		auto nit = numRe.globalMatch(text);
		while (nit.hasNext())
		{
			const auto m = nit.next();
			setFormat(m.capturedStart(), m.capturedLength(), numberFormat);
		}

		// Cadenas
		static const QRegularExpression strRe(QStringLiteral("\"[^\"]*\""));
		auto sit = strRe.globalMatch(text);
		while (sit.hasNext())
		{
			const auto m = sit.next();
			setFormat(m.capturedStart(), m.capturedLength(), stringFormat);
		}
	}

private:
	QTextCharFormat commentFormat;
	QTextCharFormat directiveFormat;
	QTextCharFormat numberFormat;
	QTextCharFormat registerFormat;
	QTextCharFormat stringFormat;
};

} // namespace

EditorView::EditorView(QWidget* parent)
	: QPlainTextEdit(parent)
{
	setFont(monospaceFont(10));
	setTabStopDistance(40);
	setLineWrapMode(QPlainTextEdit::NoWrap);
	new MipsHighlighter(document());
}

void EditorView::loadFromFile(const QString& path)
{
	QFile file(path);
	if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) return;
	QTextStream in(&file);
	setPlainText(in.readAll());
	file.close();
	filePath_ = path;
	document()->setModified(false);
	emit fileChanged(path);
}

bool EditorView::saveToFile(const QString& path)
{
	QFile file(path);
	if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) return false;
	QTextStream out(&file);
	out << toPlainText();
	file.close();
	filePath_ = path;
	document()->setModified(false);
	emit fileChanged(path);
	return true;
}

void EditorView::highlightPipeline(const Simulator* sim)
{
	if (!sim) return;

	QList<QTextEdit::ExtraSelection> selections;
	auto addSelection = [this, &selections](const WORD32 address, const QColor color) {
		const int line = static_cast<int>(address / 4);
		if (line < 0 || line >= document()->blockCount()) return;
		QTextCursor cursor(document()->findBlockByNumber(line));
		cursor.select(QTextCursor::LineUnderCursor);
		QTextEdit::ExtraSelection selection;
		selection.cursor = cursor;
		selection.format.setBackground(color);
		selection.format.setProperty(QTextFormat::FullWidthSelection, true);
		selections.append(selection);
	};

	addSelection(sim->cpu().PC, mipsColor(MIPS_YELLOW));
	if (sim->pipe().if_id.active) addSelection(sim->pipe().if_id.IR, mipsColor(MIPS_CYAN));
	if (sim->pipe().integer.active) addSelection(sim->pipe().integer.IR, mipsColor(MIPS_RED));
	if (sim->pipe().ex_mem.active) addSelection(sim->pipe().ex_mem.IR, mipsColor(MIPS_GREEN));
	if (sim->pipe().mem_wb.active) addSelection(sim->pipe().mem_wb.IR, mipsColor(MIPS_MAGENTA));
	for (int j = 0; j < static_cast<int>(sim->addLatency()) && j < 10; ++j)
		if (sim->pipe().a[j].active) addSelection(sim->pipe().a[j].IR, mipsColor(MIPS_DGREEN));
	for (int j = 0; j < static_cast<int>(sim->mulLatency()) && j < 10; ++j)
		if (sim->pipe().m[j].active) addSelection(sim->pipe().m[j].IR, mipsColor(MIPS_DCYAN));
	if (sim->pipe().div.active) addSelection(sim->pipe().div.IR, mipsColor(MIPS_DYELLOW));

	setExtraSelections(selections);
}

} // namespace qtmips64
