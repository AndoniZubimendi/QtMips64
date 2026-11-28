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
// Instructions view
// ===========================================================================

class InstructionsCanvas : public QWidget
{
public:
	explicit InstructionsCanvas(Simulator* sim)
		: QWidget(nullptr), sim_(sim)
	{
		setAttribute(Qt::WA_OpaquePaintEvent);
	}

	static int lineHeight() {
		return QFontMetrics(monospaceFont(10)).height() + 2;
	}

	void refreshCanvas()
	{
		const int lh = lineHeight();
		setFixedSize(700, qMax(20, static_cast<int>(sim_->history().entries()) * lh + 10));
		update();
	}

protected:
	void paintEvent(QPaintEvent* event) override
	{
		QPainter p(this);
		p.fillRect(event->rect(), Qt::white);
		p.setFont(monospaceFont(10));
		const QFontMetrics fm(p.font());
		const int lh = lineHeight();
		const int first = qMax(0, event->rect().top() / lh);
		const int last = qMin(static_cast<int>(sim_->history().entries()) - 1,
		                      event->rect().bottom() / lh + 1);

		for (int i = first; i <= last; ++i)
		{
			const auto index = sim_->history()[i].IR / 4;
			QString text = index < sim_->assembly().size()
				? fromUtf8(sim_->assembly()[index]) : QString();
			const unsigned now = sim_->stats().cycles >= sim_->history()[i].start_cycle
				? sim_->stats().cycles - sim_->history()[i].start_cycle : 500;
			PipelineStatus cause = PipelineStatus::Ok;
			if (now < 500)
				cause = sim_->history()[i].status[now].cause;

			if (cause == PipelineStatus::Raw || cause == PipelineStatus::Waw || cause == PipelineStatus::Structural)
				p.setPen(mipsColor(MIPS_BLUE));
			else if (cause == PipelineStatus::Stalled)
				p.setPen(mipsColor(MIPS_GREY));
			else
				p.setPen(Qt::black);
			p.drawText(5, i * lh + fm.ascent() + 1, text);
		}
	}

private:
	Simulator* sim_;
};

InstructionsView::InstructionsView(Simulator* sim, QWidget* parent)
	: QScrollArea(parent),
	  sim_(sim),
	  canvas_(new InstructionsCanvas(sim))
{
	setWidgetResizable(false);
	setFrameShape(QFrame::NoFrame);
	setMinimumSize(240, 160);
	setWidget(canvas_);
}

void InstructionsView::refresh(const bool follow) const {
	canvas_->refreshCanvas();
	if (follow)
		verticalScrollBar()->setValue(verticalScrollBar()->maximum());
}


} // namespace qtmips64
