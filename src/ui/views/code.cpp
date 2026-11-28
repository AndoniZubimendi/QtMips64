// QtMips64 - port portable a Qt6 de WinMIPS64.
#include "views.h"

#include "dialogs.h"
#include "history.h"
#include "simulator.h"
#include "ui_utils.h"
#include "views_common.h"

#include <QAbstractTableModel>
#include <QFontMetrics>
#include <QHeaderView>
#include <QKeyEvent>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QScrollBar>
#include <QStringList>
#include <QStyledItemDelegate>
#include <QTransform>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace qtmips64 {

// ===========================================================================
// Code view
// ===========================================================================

class CodeCanvas : public QWidget
{
public:
	CodeCanvas(Simulator* sim, CodeView* view)
		: QWidget(nullptr), sim_(sim), view_(view)
	{
		setAttribute(Qt::WA_OpaquePaintEvent);
		setFocusPolicy(Qt::NoFocus);
	}

	static int lineHeight() {
		return QFontMetrics(monospaceFont(10)).height() + 2;
	}

	void refreshCanvas(const bool followPc)
	{
		const int total = static_cast<int>(sim_->codeSize() / 4);
		const int lh = lineHeight();
		const int width = qMax(1000, view_->viewport()->width() - 2);
		const int height = qMax(1, total * lh);
		if (size() != QSize(width, height))
			setFixedSize(width, height);

		if (followPc)
		{
			const int pcLine = static_cast<int>(sim_->cpu().PC / 4);
			const int top = pcLine * lh;
			const int viewHeight = view_->viewport()->height();
			const int current = view_->verticalScrollBar()->value();
			if (top < current || top + lh > current + viewHeight)
				view_->verticalScrollBar()->setValue(
					qMax(0, top - viewHeight + 2 * lh));
		}
		update();
	}

protected:
	void paintEvent(QPaintEvent* event) override
	{
		QPainter p(this);
		p.fillRect(event->rect(), Qt::white);

		QFont font = monospaceFont(10);
		p.setFont(font);
		QFontMetrics fm(font);
		const int lh = lineHeight();
		const int first = qMax(0, event->rect().top() / lh);
		const int last = qMin(static_cast<int>(sim_->codeSize() / 4) - 1,
		                      event->rect().bottom() / lh + 1);

		for (int line = first; line <= last; ++line)
		{
			WORD32 address = static_cast<WORD32>(line * 4);
			QColor background = Qt::white;

			if (address == sim_->cpu().PC) background = mipsColor(MIPS_YELLOW);
			if (sim_->pipe().if_id.active && address == sim_->pipe().if_id.IR)
				background = mipsColor(MIPS_CYAN);
			if (sim_->pipe().integer.active && address == sim_->pipe().integer.IR)
				background = mipsColor(MIPS_RED);
			if (sim_->pipe().ex_mem.active && address == sim_->pipe().ex_mem.IR)
				background = mipsColor(MIPS_GREEN);
			if (sim_->pipe().mem_wb.active && address == sim_->pipe().mem_wb.IR)
				background = mipsColor(MIPS_MAGENTA);
			for (int j = 0; j < static_cast<int>(sim_->addLatency()) && j < 10; ++j)
				if (sim_->pipe().a[j].active && address == sim_->pipe().a[j].IR)
					background = mipsColor(MIPS_DGREEN);
			for (int j = 0; j < static_cast<int>(sim_->mulLatency()) && j < 10; ++j)
				if (sim_->pipe().m[j].active && address == sim_->pipe().m[j].IR)
					background = mipsColor(MIPS_DCYAN);
			if (sim_->pipe().div.active && address == sim_->pipe().div.IR)
				background = mipsColor(MIPS_DYELLOW);

			const int top = line * lh;
			p.fillRect(0, top, width(), lh, background);

			QColor textColor = Qt::black;
			if (sim_->cpu().cstat[address] & BreakpointFlag) textColor = mipsColor(MIPS_BLUE);
			else if (sim_->cpu().cstat[address] & AssemblyErrorFlag) textColor = mipsColor(MIPS_RED);
			p.setPen(textColor);

			QString source = line < static_cast<int>(sim_->codelines().size())
				? fromUtf8(sim_->codelines()[static_cast<size_t>(line)])
				: QString();
			QString marker = (sim_->cpu().cstat[address] & BranchPredictedFlag) ? QString(QChar(0x00AB)) : " ";
			QString text = addressToHex(address, sim_->codeSize()) + marker +
				word32ToHex(pack32(&sim_->cpu().code[address])) + " " + source;
			p.drawText(4, top + fm.ascent() + 1, text);
		}
	}

	void mouseDoubleClickEvent(QMouseEvent* event) override
	{
		if (event->button() != Qt::LeftButton) return;
		const int line = event->position().toPoint().y() / lineHeight();
		const auto address = static_cast<WORD32>(line * 4);
		if (address >= sim_->codeSize()) return;
		sim_->toggleBreakpoint(address);
		view_->notifyChanged();
		update();
	}

private:
	Simulator* sim_;
	CodeView* view_;
};

CodeView::CodeView(Simulator* sim, QWidget* parent)
	: QScrollArea(parent),
	  sim_(sim),
	  canvas_(new CodeCanvas(sim, this))
{
	setWidgetResizable(false);
	setFrameShape(QFrame::NoFrame);
	setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
	setFocusPolicy(Qt::StrongFocus);
	setMinimumSize(240, 160);
	setWidget(canvas_);
}

void CodeView::resizeEvent(QResizeEvent* event)
{
	QScrollArea::resizeEvent(event);
	refresh(false);
}

void CodeView::refresh(const bool followPc) const {
	canvas_->refreshCanvas(followPc);
}

void CodeView::notifyChanged()
{
	emit stateChanged();
}

} // namespace qtmips64
