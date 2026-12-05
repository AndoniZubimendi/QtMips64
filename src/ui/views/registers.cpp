// QtMips64 - port portable a Qt6 de WinMIPS64.
#include "views.h"

#include "dialogs.h"
#include "history.h"
#include "register_names.h"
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
#include <utility>

namespace qtmips64 {

// ===========================================================================
// Registers view
// ===========================================================================

class RegistersCanvas : public QWidget
{
	Q_OBJECT
public:
	RegistersCanvas(Simulator* sim, RegistersView* view)
		: QWidget(nullptr), sim_(sim), view_(view)
	{
		setAttribute(Qt::WA_OpaquePaintEvent);
		setMouseTracking(true);
	}

	static int lineHeight() {
		return QFontMetrics(monospaceFont(10)).height() + 2;
	}

	void refreshCanvas()
	{
		const int lh = lineHeight();
		setFixedSize(600, 32 * lh + 6);
		if (hoverRow_ >= 0)
			setToolTip(tooltipFor(hoverRow_));
		update();
	}

	void setHighlightedRegisters(std::vector<int> registers)
	{
		highlighted_ = std::move(registers);
		update();
	}

	void clearHighlightedRegisters()
	{
		highlighted_.clear();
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
		const int baseline = fm.ascent() + 1;

		for (int i = 0; i < 32; ++i)
		{
			const int y = i * lh;
			if (y + lh < event->rect().top() || y > event->rect().bottom())
				continue;

			if (std::find(highlighted_.begin(), highlighted_.end(), i) !=
			    highlighted_.end())
				p.fillRect(0, y, FpColumnX, lh, QColor(215, 232, 255));
			if (std::find(highlighted_.begin(), highlighted_.end(), i + 32) !=
			    highlighted_.end())
				p.fillRect(FpColumnX, y, width() - FpColumnX, lh,
				           QColor(215, 232, 255));

			char name[32];
			registerName(i, name, sim_->registersAsNumbers());
			QString displayName = QString::fromLatin1(name).trimmed();

			p.setPen(sourceColor(sim_->cpu().rreg[i].source, false));
			p.drawText(IntNameX, y + baseline, displayName);
			p.drawText(IntValueX, y + baseline,
			           word64ToHex(sim_->cpu().rreg[i].val));

			DOUBLE64 number;
			number.s = static_cast<SIGNED64>(sim_->cpu().rreg[i + 32].val);
			p.setPen(sourceColor(sim_->cpu().rreg[i + 32].source, true));
			p.drawText(FpNameX, y + baseline, QString("F%1=").arg(i));
			p.drawText(FpValueX, y + baseline, doubleToText(number.d));
		}
	}

	void mousePressEvent(QMouseEvent* event) override
	{
		if (event->button() != Qt::LeftButton)
		{
			QWidget::mousePressEvent(event);
			return;
		}
		const QPoint pos = event->position().toPoint();
		const int row = pos.y() / lineHeight();
		if (row < 0 || row >= 32)
		{
			QWidget::mousePressEvent(event);
			return;
		}
		const bool fp = pos.x() >= FpColumnX;
		view_->notifyRegisterSelected(fp ? row + 32 : row);
		QWidget::mousePressEvent(event);
	}

	void mouseDoubleClickEvent(QMouseEvent* event) override
	{
		if (event->button() != Qt::LeftButton) return;
		const int row = event->position().toPoint().y() / lineHeight();
		if (row < 0 || row >= 32) return;

		const bool fp = event->position().toPoint().x() >= FpColumnX;
		const int index = fp ? row + 32 : row;

		if (!(event->modifiers() & Qt::ControlModifier))
		{
			view_->notifyRegisterActivated(index);
			return;
		}

		if (sim_->cpu().rreg[index].source != RegisterSource::Register) return;
		if (!fp && row == 0) return;

		if (fp)
		{
			DOUBLE64 number;
			number.s = static_cast<SIGNED64>(sim_->cpu().rreg[index].val);
			DoubleValueDialog dialog(this, tr("Floating Point Register"),
			                         QString("F%1=").arg(row),
			                         doubleToText(number.d));
			if (dialog.exec() != QDialog::Accepted) return;
			number.d = atof(dialog.value().toLatin1().constData());
			sim_->setRegisterValue(static_cast<std::size_t>(index), number.u);
		}
		else
		{
			IntegerValueDialog dialog(this, tr("Register"),
			                          nameFor(row),
			                          sim_->cpu().rreg[index].val);
			if (dialog.exec() != QDialog::Accepted) return;
			const WORD64 value = static_cast<WORD64>(dialog.value());
			sim_->setRegisterValue(static_cast<std::size_t>(index), value);
		}

		view_->notifyChanged();
		update();
	}

	void mouseMoveEvent(QMouseEvent* event) override
	{
		const QPoint pos = event->position().toPoint();
		const int row = pos.y() / lineHeight();
		const bool overInteger = row >= 0 && row < 32 && pos.x() < FpColumnX;

		if (!overInteger)
		{
			if (hoverRow_ != -1)
			{
				hoverRow_ = -1;
				setToolTip(QString());
			}
		}
		else if (row != hoverRow_)
		{
			hoverRow_ = row;
			setToolTip(tooltipFor(row));
		}

		QWidget::mouseMoveEvent(event);
	}

	void leaveEvent(QEvent* event) override
	{
		hoverRow_ = -1;
		setToolTip(QString());
		QWidget::leaveEvent(event);
	}

private:
	static constexpr int IntNameX = 4;
	static constexpr int IntValueX = 72;
	static constexpr int FpNameX = 350;
	static constexpr int FpValueX = 420;
	static constexpr int FpColumnX = 340;

	static QString conventionNameFor(const int reg) {
		char buffer[32];
		registerName(reg, buffer, false);
		QString name = QString::fromLatin1(buffer).trimmed();
		if (name.endsWith(QLatin1Char('=')))
		{
			name.chop(1);
			name = name.trimmed();
		}
		return name;
	}

	QString tooltipFor(const int reg) const
	{
		const QString formal = QString("R%1").arg(reg);
		const QString conventional = conventionNameFor(reg);
		const QString primary = sim_->registersAsNumbers() ? formal : conventional;
		const QString secondary = sim_->registersAsNumbers() ? conventional : formal;
		const auto value = static_cast<qint64>(sim_->cpu().rreg[reg].val);

		return QString("%1 (%2)\nDecimal: %3\nHex: 0x%4")
			.arg(primary, secondary)
			.arg(value)
			.arg(word64ToHex(sim_->cpu().rreg[reg].val));
	}

	QString nameFor(const int reg) const
	{
		char buffer[32];
		registerName(reg, buffer, sim_->registersAsNumbers());
		return QString::fromLatin1(buffer).trimmed();
	}

	Simulator* sim_;
	RegistersView* view_;
	int hoverRow_ = -1;
	std::vector<int> highlighted_;
};

RegistersView::RegistersView(Simulator* sim, QWidget* parent)
	: QScrollArea(parent),
	  sim_(sim),
	  canvas_(new RegistersCanvas(sim, this))
{
	setWidgetResizable(false);
	setFrameShape(QFrame::NoFrame);
	setFocusPolicy(Qt::StrongFocus);
	setMinimumSize(240, 160);
	setWidget(canvas_);
}

void RegistersView::refresh() const {
	canvas_->refreshCanvas();
}

void RegistersView::notifyChanged()
{
	emit stateChanged();
}

void RegistersView::setHighlightedRegisters(std::vector<int> registers)
{
	canvas_->setHighlightedRegisters(std::move(registers));
}

void RegistersView::clearHighlightedRegisters()
{
	canvas_->clearHighlightedRegisters();
}

void RegistersView::notifyRegisterSelected(const int reg)
{
	emit registerSelected(reg);
}

void RegistersView::notifyRegisterActivated(const int reg)
{
	emit registerActivated(reg);
}


} // namespace qtmips64

#include "registers.moc"
