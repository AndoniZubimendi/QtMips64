// QtMips64 - port portable a Qt6 de WinMIPS64.
#include "views.h"

#include "dialogs.h"
#include "history.h"
#include "parser.h"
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
// Data view
// ===========================================================================

class DataCanvas : public QWidget
{
	Q_OBJECT
public:
	DataCanvas(Simulator* sim, DataView* view)
		: QWidget(nullptr), sim_(sim), view_(view)
	{
		setAttribute(Qt::WA_OpaquePaintEvent);
	}

	static int lineHeight() {
		return QFontMetrics(monospaceFont(10)).height() + 2;
	}

	void refreshCanvas()
	{
		const int rows = static_cast<int>(sim_->dataSize() / STEP);
		setFixedSize(900, qMax(1, rows * lineHeight() + 6));
		update();
	}

	void setHighlightedAddress(const WORD32 address)
	{
		hasHighlight_ = true;
		highlightAddress_ = address;
		update();
	}

	void clearHighlight()
	{
		hasHighlight_ = false;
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
		const int rows = static_cast<int>(sim_->dataSize() / STEP);
		const int last = qMin(rows - 1, event->rect().bottom() / lh + 1);

		for (int row = first; row <= last; ++row)
		{
			const auto address = static_cast<unsigned>(row * STEP);
			const auto value = pack(&sim_->cpu().data[address]);
			QString source = row < static_cast<int>(sim_->datalines().size())
				? fromUtf8(sim_->datalines()[static_cast<size_t>(row)])
				: QString();
			if (hasHighlight_ && address == highlightAddress_)
				p.fillRect(0, row * lh, width(), lh, QColor(215, 232, 255));
			QString text = addressToHex(address, sim_->dataSize()) + "  " +
				word64ToHex(value) + " " + source;
			p.setPen(Qt::black);
			p.drawText(4, row * lh + fm.ascent() + 1, text);
		}
	}

	void mousePressEvent(QMouseEvent* event) override
	{
		if (event->button() == Qt::LeftButton)
		{
			const int row = event->position().toPoint().y() / lineHeight();
			if (row >= 0)
			{
				const auto address = static_cast<unsigned>(row * STEP);
				if (address < sim_->dataSize())
					view_->notifyAddressSelected(address);
			}
		}
		QWidget::mousePressEvent(event);
	}

	void mouseDoubleClickEvent(QMouseEvent* event) override
	{
		const int row = event->position().toPoint().y() / lineHeight();
		if (row < 0) return;
		const auto address = static_cast<unsigned>(row * STEP);
		if (address >= sim_->dataSize()) return;

		if (event->button() == Qt::LeftButton)
		{
			HexValueDialog dialog(this, tr("Change Data Memory"),
			                      tr("Address:"), word64ToHex(pack(&sim_->cpu().data[address])),
			                      16);
			if (dialog.exec() != QDialog::Accepted) return;
			const auto value = strtoint64(
				const_cast<char*>(dialog.value().toLatin1().constData()),
				nullptr, 16);
			sim_->writeData64(address, value);
		}
		else if (event->button() == Qt::RightButton)
		{
			DOUBLE64 number;
			number.u = pack(&sim_->cpu().data[address]);
			const QString current = doubleToText(number.d);
			double test = atof(current.toLatin1().constData());
			if (number.u != 0 && test == 0.0) return;

			DoubleValueDialog dialog(this, tr("Change Data Memory (FP)"),
			                         tr("Address:"), current);
			if (dialog.exec() != QDialog::Accepted) return;
			number.d = atof(dialog.value().toLatin1().constData());
			sim_->writeData64(address, number.u);
		}
		else
		{
			return;
		}

		view_->notifyChanged();
		update();
	}

private:
	Simulator* sim_;
	DataView* view_;
	bool hasHighlight_ = false;
	WORD32 highlightAddress_ = 0;
};

DataView::DataView(Simulator* sim, QWidget* parent)
	: QScrollArea(parent),
	  sim_(sim),
	  canvas_(new DataCanvas(sim, this))
{
	setWidgetResizable(false);
	setFrameShape(QFrame::NoFrame);
	setFocusPolicy(Qt::StrongFocus);
	setMinimumSize(240, 160);
	setWidget(canvas_);
}

void DataView::refresh() const {
	canvas_->refreshCanvas();
}

void DataView::notifyChanged()
{
	emit stateChanged();
}

void DataView::highlightAddress(const WORD32 address)
{
	canvas_->setHighlightedAddress(address);
}

void DataView::clearHighlight()
{
	canvas_->clearHighlight();
}

void DataView::notifyAddressSelected(const WORD32 address)
{
	emit addressSelected(address);
}


} // namespace qtmips64

#include "data.moc"
