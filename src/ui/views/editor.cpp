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
#include <QTimer>
#include <QMouseEvent>
#include <QPainter>
#include <QScrollBar>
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
		mnemonicFormat.setForeground(Qt::blue);
		mnemonicFormat.setFontWeight(QFont::Bold);
		labelFormat.setForeground(Qt::darkMagenta);
		identifierFormat.setForeground(Qt::darkCyan);
	}

protected:
	void highlightBlock(const QString& text) override
	{
		// Identificadores (etiquetas de salto, símbolos)
		static const QRegularExpression idRe(QStringLiteral("\\b[A-Za-z_][A-Za-z0-9_]*\\b"));
		auto iit = idRe.globalMatch(text);
		while (iit.hasNext())
		{
			const auto m = iit.next();
			setFormat(m.capturedStart(), m.capturedLength(), identifierFormat);
		}

		// Mnemónicos
		static const QRegularExpression mnemonicRe(QStringLiteral(
			"\\b(?:lb|lbu|sb|lh|lhu|sh|lw|lwu|sw|ld|sd|l\\.d|s\\.d|halt|"
			"daddi|daddui|andi|ori|xori|lui|slti|sltiu|beq|bne|beqz|bnez|j|jr|jal|jalr|"
			"dsll|dsrl|dsra|dsllv|dsrlv|dsrav|movz|movn|nop|and|or|xor|slt|sltu|"
			"dadd|daddu|dsub|dsubu|dmul|dmulu|ddiv|ddivu|add\\.d|sub\\.d|mul\\.d|div\\.d|"
			"mov\\.d|cvt\\.d\\.l|cvt\\.l\\.d|c\\.lt\\.d|c\\.le\\.d|c\\.eq\\.d|"
			"bc1f|bc1t|mtc1|mfc1)\\b"),
			QRegularExpression::CaseInsensitiveOption);
		auto mit = mnemonicRe.globalMatch(text);
		while (mit.hasNext())
		{
			const auto m = mit.next();
			setFormat(m.capturedStart(), m.capturedLength(), mnemonicFormat);
		}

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

		// Etiquetas (globales y locales con punto)
		static const QRegularExpression labelRe(QStringLiteral("\\.?[A-Za-z_][A-Za-z0-9_.]*:"));
		auto lit = labelRe.globalMatch(text);
		while (lit.hasNext())
		{
			const auto m = lit.next();
			setFormat(m.capturedStart(), m.capturedLength(), labelFormat);
		}

		// Registros
		static const QRegularExpression regRe(QStringLiteral("\\$?[RrFf][0-9]+|\\$[0-9]+|\\$[A-Za-z][A-Za-z0-9]*"));
		auto rit = regRe.globalMatch(text);
		while (rit.hasNext())
		{
			const auto m = rit.next();
			setFormat(m.capturedStart(), m.capturedLength(), registerFormat);
		}

		// Números hexadecimales y decimales
		static const QRegularExpression numRe(QStringLiteral("(?<![A-Za-z0-9_])-?(?:0[xX][0-9A-Fa-f]+|[0-9]+)"));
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
	QTextCharFormat mnemonicFormat;
	QTextCharFormat labelFormat;
	QTextCharFormat identifierFormat;
};

} // namespace

class LineNumberArea : public QWidget
{
public:
	explicit LineNumberArea(EditorView* editor)
		: QWidget(editor), editor_(editor) {}

	QSize sizeHint() const override
	{
		return QSize(editor_->lineNumberAreaWidth(), 0);
	}

protected:
	void paintEvent(QPaintEvent* event) override
	{
		editor_->lineNumberAreaPaintEvent(event);
	}

private:
	EditorView* editor_;
};

EditorView::EditorView(Simulator* sim, QWidget* parent)
	: QPlainTextEdit(parent), sim_(sim)
{
	setFont(monospaceFont(10));
	setTabStopDistance(40);
	setLineWrapMode(QPlainTextEdit::NoWrap);
	lineNumberArea_ = new LineNumberArea(this);
	connect(document(), &QTextDocument::blockCountChanged, this, [this](int) {
		setViewportMargins(lineNumberAreaWidth(), 0, 0, 0);
	});
	connect(verticalScrollBar(), &QScrollBar::valueChanged, this, [this](int) {
		lineNumberArea_->update();
	});
	connect(this, &QPlainTextEdit::updateRequest, this, [this](const QRect& rect, int dy) {
		updateLineNumberArea(rect, dy);
	});
	setViewportMargins(lineNumberAreaWidth(), 0, 0, 0);
	new MipsHighlighter(document());
	validationTimer_ = new QTimer(this);
	validationTimer_->setSingleShot(true);
	validationTimer_->setInterval(400);
	connect(validationTimer_, &QTimer::timeout, this, &EditorView::runValidation);
	connect(this, &QPlainTextEdit::textChanged, this, [this]() {
		clearErrorLine();
		eventLine_ = 0;
		diagnostics_.clear();
		highlightPipeline(sim_);
		if (validationTimer_) validationTimer_->start();
	});
	connect(this, &QPlainTextEdit::cursorPositionChanged, this, [this]() {
		if (!sim_) return;
		const int sourceLine = textCursor().blockNumber() + 1;
		const std::vector<int>& lineNumbers = sim_->codeLineNumbers();
		for (int slot = 0; slot < static_cast<int>(lineNumbers.size()); ++slot)
		{
			if (lineNumbers[slot] == sourceLine)
			{
				emit addressSelected(static_cast<WORD32>(slot * 4));
				break;
			}
		}
	});
}

int EditorView::lineNumberAreaWidth() const
{
	int digits = 1;
	int max = qMax(1, document()->blockCount());
	while (max >= 10)
	{
		max /= 10;
		++digits;
	}
	return 12 + fontMetrics().horizontalAdvance(QLatin1Char('9')) * digits;
}

void EditorView::updateLineNumberArea(const QRect& rect, int dy)
{
	if (dy)
		lineNumberArea_->scroll(0, dy);
	else
		lineNumberArea_->update(0, rect.y(), lineNumberArea_->width(), rect.height());

	if (rect.contains(viewport()->rect()))
		setViewportMargins(lineNumberAreaWidth(), 0, 0, 0);
}

void EditorView::lineNumberAreaPaintEvent(QPaintEvent* event)
{
	QPainter painter(lineNumberArea_);
	painter.fillRect(event->rect(), QColor(240, 240, 240));

	QTextBlock block = firstVisibleBlock();
	int blockNumber = block.blockNumber();
	int top = static_cast<int>(blockBoundingGeometry(block).translated(contentOffset()).top());
	int bottom = top + static_cast<int>(blockBoundingRect(block).height());

	while (block.isValid() && top <= event->rect().bottom())
	{
		if (block.isVisible() && bottom >= event->rect().top())
		{
			const QString number = QString::number(blockNumber + 1);
			if (eventLine_ == blockNumber + 1)
			{
				painter.fillRect(0, top, 3, fontMetrics().height(), QColor(0, 0, 220));
				painter.setPen(QColor(0, 0, 150));
			}
			else
			{
				painter.setPen(Qt::darkGray);
			}
			painter.drawText(0, top, lineNumberArea_->width() - 4,
			                 fontMetrics().height(), Qt::AlignRight, number);
		}
		block = block.next();
		top = bottom;
		bottom = top + static_cast<int>(blockBoundingRect(block).height());
		++blockNumber;
	}
}

void EditorView::resizeEvent(QResizeEvent* event)
{
	QPlainTextEdit::resizeEvent(event);
	const QRect cr = contentsRect();
	lineNumberArea_->setGeometry(QRect(cr.left(), cr.top(), lineNumberAreaWidth(), cr.height()));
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
	eventLine_ = 0;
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

void EditorView::runValidation()
{
	diagnostics_ = validateSource(toPlainText().toStdString());
	QString message;
	if (!diagnostics_.empty())
	{
		const Diagnostic& diagnostic = diagnostics_.front();
		message = QString("Línea %1, columna %2: %3")
			.arg(diagnostic.location.line)
			.arg(diagnostic.location.column)
			.arg(QString::fromStdString(diagnostic.message));
	}
	emit validationChanged(message);
	highlightPipeline(sim_);
}

void EditorView::centerOnAddress(const WORD32 address)
{
	if (!sim_) return;
	const int slot = static_cast<int>(address / 4);
	const std::vector<int>& lineNumbers = sim_->codeLineNumbers();
	if (slot < 0 || slot >= static_cast<int>(lineNumbers.size())) return;
	const int sourceLine = lineNumbers[slot];
	if (sourceLine <= 0 || sourceLine > document()->blockCount()) return;
	QTextCursor cursor(document()->findBlockByNumber(sourceLine - 1));
	setTextCursor(cursor);
	centerCursor();
}

void EditorView::highlightEvent(const WORD32 address)
{
	if (!sim_) return;
	const int slot = static_cast<int>(address / 4);
	const std::vector<int>& lineNumbers = sim_->codeLineNumbers();
	if (slot < 0 || slot >= static_cast<int>(lineNumbers.size())) return;
	eventLine_ = lineNumbers[slot];
	highlightPipeline(sim_);
}

void EditorView::clearEventHighlight()
{
	eventLine_ = 0;
	highlightPipeline(sim_);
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

	for (const Diagnostic& diagnostic : diagnostics_)
	{
		const int line = diagnostic.location.line - 1;
		if (line < 0 || line >= document()->blockCount()) continue;
		QTextCursor cursor(document()->findBlockByNumber(line));
		cursor.select(QTextCursor::LineUnderCursor);
		QTextEdit::ExtraSelection selection;
		selection.cursor = cursor;
		selection.format.setBackground(QColor(255, 210, 210));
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
	if (eventLine_ > 0 && eventLine_ <= document()->blockCount())
	{
		QTextCursor cursor(document()->findBlockByNumber(eventLine_ - 1));
		cursor.select(QTextCursor::LineUnderCursor);
		QTextEdit::ExtraSelection selection;
		selection.cursor = cursor;
		selection.format.setBackground(QColor(90, 150, 255, 80));
		selection.format.setUnderlineStyle(QTextCharFormat::SingleUnderline);
		selection.format.setUnderlineColor(QColor(0, 0, 220));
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
