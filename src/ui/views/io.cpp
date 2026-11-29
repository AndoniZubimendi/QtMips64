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
// I/O view
// ===========================================================================

class IOCanvas : public QWidget
{
public:
	IOCanvas(Simulator* sim, IOView* view)
		: QWidget(nullptr), sim_(sim), view_(view)
	{
		setAttribute(Qt::WA_OpaquePaintEvent);
		setFocusPolicy(Qt::StrongFocus);
	}

	static int lineHeight()
	{
		return QFontMetrics(monospaceFont(9)).height();
	}

	static int charWidth()
	{
		const int width = QFontMetrics(monospaceFont(9)).horizontalAdvance(QLatin1Char('M'));
		return qMax(7, width);
	}

	void refreshCanvas()
	{
		if (sim_->terminal().drawit())
		{
			const QSize available = view_->viewport()->size();
			const QSize target(qMax(120, available.width()),
			                   qMax(120, available.height()));
			if (size() != target)
				setFixedSize(target);
			update();
			return;
		}

		const int cw = charWidth();
		const int lh = lineHeight();
		const int width = qMax(640, 82 * cw);
		const int height = qMax(440, static_cast<int>(sim_->terminal().nlines() + 2) * lh + 16);
		if (size() != QSize(width, height))
			setFixedSize(width, height);
		update();
	}

protected:
	void paintEvent(QPaintEvent* event) override
	{
		QPainter p(this);
		p.fillRect(event->rect(), Qt::white);

		const int cw = charWidth();
		const int lh = lineHeight();

		const auto font = monospaceFont(9);
		p.setFont(font);
		const QFontMetrics fm(font);
		const QString terminal = fromUtf8(sim_->terminal().text());
		const QStringList lines = terminal.split(QLatin1Char('\n'));
		const int textHeight = sim_->terminal().drawit()
			? qMax(0, static_cast<int>(lines.size()) * lh) : 0;

		if (sim_->terminal().drawit())
		{
			const int margin = 4;
			const int availableWidth = qMax(1, width() - 2 * margin);
			const int availableHeight = qMax(1, height() - textHeight - 2 * margin);
			const int cell = qMax(1, qMin(availableWidth / GSXY,
			                              availableHeight / GSXY));
			const int size = GSXY * cell;
			const int originX = (width() - size) / 2;
			const int originY = margin + textHeight +
				qMax(0, (availableHeight - size) / 2);

			for (int i = 0; i < GSXY * GSXY; ++i)
			{
				if (sim_->terminal().screen()[i] == MIPS_WHITE) continue;
				const int x = i % GSXY;
				const int y = GSXY - 1 - i / GSXY;
				p.fillRect(originX + cell * x, originY + cell * y,
				           cell, cell, terminalColor(sim_->terminal().screen()[i]));
			}

			p.setPen(Qt::black);
			p.setBrush(Qt::NoBrush);
			p.drawRect(originX, originY, size, size);
			for (int i = 1; i < GSXY; ++i)
			{
				p.drawLine(originX, originY + i * cell,
				           originX + size, originY + i * cell);
				p.drawLine(originX + i * cell, originY,
				           originX + i * cell, originY + size);
			}
		}

		int lineIndex = 0;
		for (const auto& line : lines)
		{
			p.drawText(2, lineIndex * lh + fm.ascent(), line);
			++lineIndex;
		}

		if (sim_->terminal().keyboard() == 1)
		{
			const int x = 2 + static_cast<int>(sim_->terminal().ncols()) * cw;
			const int y = static_cast<int>(sim_->terminal().nlines()) * lh + 2;
			p.fillRect(x, y, 2, qMax(2, lh - 2), Qt::black);
		}
	}

	void keyPressEvent(QKeyEvent* event) override
	{
		if (!sim_->waitingForInput())
		{
			QWidget::keyPressEvent(event);
			return;
		}

		int ch = -1;
		if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter)
			ch = 13;
		else if (event->key() == Qt::Key_Backspace)
			ch = 8;
		else
		{
			const QString text = event->text();
			if (!text.isEmpty())
				ch = text.at(0).unicode() & 0xff;
		}

		if (ch < 0)
		{
			QWidget::keyPressEvent(event);
			return;
		}

		const bool resume = sim_->inputChar(static_cast<unsigned int>(ch));
		view_->refresh();
		view_->notifyInputChanged();
		if (resume)
			view_->notifyInputReady();
	}

	void mousePressEvent(QMouseEvent*) override
	{
		setFocus(Qt::MouseFocusReason);
	}

private:
	Simulator* sim_;
	IOView* view_;
};

IOView::IOView(Simulator* sim, QWidget* parent)
	: QScrollArea(parent),
	  sim_(sim),
	  canvas_(new IOCanvas(sim, this)),
	  lastNLines_(0)
{
	setWidgetResizable(false);
	setFrameShape(QFrame::NoFrame);
	setFocusPolicy(Qt::StrongFocus);
	setMinimumSize(280, 180);
	setWidget(canvas_);
	setFocusProxy(canvas_);
}

void IOView::refresh()
{
	const bool graphics = sim_->terminal().drawit();
	setHorizontalScrollBarPolicy(graphics ? Qt::ScrollBarAlwaysOff
	                                     : Qt::ScrollBarAsNeeded);
	setVerticalScrollBarPolicy(graphics ? Qt::ScrollBarAlwaysOff
	                                   : Qt::ScrollBarAsNeeded);
	canvas_->refreshCanvas();
	if (!sim_->terminal().drawit() && sim_->terminal().nlines() != lastNLines_)
	{
		const int textHeight = static_cast<int>(sim_->terminal().nlines() + 2) * canvas_->lineHeight();
		if (textHeight > viewport()->height())
			verticalScrollBar()->setValue(verticalScrollBar()->maximum());
		else
			verticalScrollBar()->setValue(0);
		lastNLines_ = sim_->terminal().nlines();
	}
	canvas_->update();
}

void IOView::resizeEvent(QResizeEvent* event)
{
	QScrollArea::resizeEvent(event);
	if (sim_->terminal().drawit())
		canvas_->refreshCanvas();
}

void IOView::focusInput() const {
	canvas_->setFocus(Qt::OtherFocusReason);
}

void IOView::notifyInputReady()
{
	emit inputReady();
}

void IOView::notifyInputChanged()
{
	emit inputChanged();
}

} // namespace qtmips64
