// QtMips64 - port portable a Qt6 de WinMIPS64.
#include "views.h"

#include "simulator.h"
#include "ui_utils.h"
#include "views_common.h"

#include <QFile>
#include <QRegularExpression>
#include <QSyntaxHighlighter>
#include <QTextCursor>
#include <QTextStream>
#include <QMouseEvent>
#include <set>
#include <vector>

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

EditorView::EditorView(Simulator* sim, QWidget* parent)
	: QPlainTextEdit(parent), sim_(sim)
{
	setFont(monospaceFont(10));
	setTabStopDistance(40);
	setLineWrapMode(QPlainTextEdit::NoWrap);
	new MipsHighlighter(document());
	connect(this, &QPlainTextEdit::textChanged, this, [this]() { clearErrorLine(); });
}

void EditorView::mouseDoubleClickEvent(QMouseEvent* event)
{
	if (!sim_ || event->button() != Qt::LeftButton)
	{
		QPlainTextEdit::mouseDoubleClickEvent(event);
		return;
	}
	const int clickedLine = textCursor().blockNumber();
	const int sourceLine = clickedLine + 1;
	for (int slot = 0; slot < static_cast<int>(sim_->codeLineNumbers().size()); ++slot)
	{
		if (sim_->codeLineNumbers()[slot] == sourceLine)
		{
			sim_->toggleBreakpoint(static_cast<WORD32>(slot * 4));
			emit stateChanged();
			break;
		}
	}
	QPlainTextEdit::mouseDoubleClickEvent(event);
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
	// Breakpoints
	for (unsigned address = 0; address < sim->codeSize(); address += 4)
	{
		if (!(sim->cpu().cstat[address] & BreakpointFlag)) continue;
		const std::vector<int>& lineNumbers = sim->codeLineNumbers();
		const int slot = static_cast<int>(address / 4);
		int sourceLine = 0;
		if (slot >= 0 && slot < static_cast<int>(lineNumbers.size()))
			sourceLine = lineNumbers[slot];
		const int line = sourceLine > 0 ? sourceLine - 1 : slot;
		if (line < 0 || line >= document()->blockCount()) continue;
		QTextCursor cursor(document()->findBlockByNumber(line));
		cursor.select(QTextCursor::LineUnderCursor);
		QTextEdit::ExtraSelection selection;
		selection.cursor = cursor;
		selection.format.setForeground(QColor(0, 0, 180));
		selection.format.setProperty(QTextFormat::FullWidthSelection, true);
		selections.append(selection);
	}

	std::set<WORD32> addresses;
	addresses.insert(sim->cpu().PC);
	if (sim->pipe().if_id.active) addresses.insert(sim->pipe().if_id.IR);
	if (sim->pipe().integer.active) addresses.insert(sim->pipe().integer.IR);
	if (sim->pipe().ex_mem.active) addresses.insert(sim->pipe().ex_mem.IR);
	if (sim->pipe().mem_wb.active) addresses.insert(sim->pipe().mem_wb.IR);
	for (int j = 0; j < static_cast<int>(sim->addLatency()) && j < 10; ++j)
		if (sim->pipe().a[j].active) addresses.insert(sim->pipe().a[j].IR);
	for (int j = 0; j < static_cast<int>(sim->mulLatency()) && j < 10; ++j)
		if (sim->pipe().m[j].active) addresses.insert(sim->pipe().m[j].IR);
	if (sim->pipe().div.active) addresses.insert(sim->pipe().div.IR);

	for (const WORD32 address : addresses)
	{
		const QColor color = pipelineColorForAddress(sim, address);
		if (color == Qt::white) continue;
		int sourceLine = 0;
		const std::vector<int>& lineNumbers = sim->codeLineNumbers();
		const int slot = static_cast<int>(address / 4);
		if (slot >= 0 && slot < static_cast<int>(lineNumbers.size()))
			sourceLine = lineNumbers[slot];
		const int line = sourceLine > 0 ? sourceLine - 1 : slot;
		if (line < 0 || line >= document()->blockCount()) continue;
		QTextCursor cursor(document()->findBlockByNumber(line));
		cursor.select(QTextCursor::LineUnderCursor);
		QTextEdit::ExtraSelection selection;
		selection.cursor = cursor;
		selection.format.setBackground(color);
		selection.format.setProperty(QTextFormat::FullWidthSelection, true);
		selections.append(selection);
	}
	if (errorLine_ > 0 && errorLine_ <= document()->blockCount())
	{
		QTextCursor cursor(document()->findBlockByNumber(errorLine_ - 1));
		cursor.select(QTextCursor::LineUnderCursor);
		QTextEdit::ExtraSelection selection;
		selection.cursor = cursor;
		selection.format.setBackground(QColor(255, 180, 180));
		selection.format.setProperty(QTextFormat::FullWidthSelection, true);
		selections.append(selection);
	}
	setExtraSelections(selections);
}

} // namespace qtmips64
