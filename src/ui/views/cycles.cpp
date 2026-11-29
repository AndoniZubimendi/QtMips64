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
// Cycles view
// ===========================================================================

namespace {

constexpr int CycleRowHeight = 14;
constexpr int CycleColumnWidth = 32;

QColor cycleStageColor(const Stage stage)
{
	switch (stage)
	{
	case Stage::Fetch: return mipsColor(MIPS_YELLOW);
	case Stage::Decode: return mipsColor(MIPS_CYAN);
	case Stage::IntEx: return mipsColor(MIPS_RED);
	case Stage::MulEx: return mipsColor(MIPS_DCYAN);
	case Stage::AddEx: return mipsColor(MIPS_DGREEN);
	case Stage::DivEx: return mipsColor(MIPS_DYELLOW);
	case Stage::Memory: return mipsColor(MIPS_GREEN);
	case Stage::WriteBack: return mipsColor(MIPS_MAGENTA);
	default: return QColor();
	}
}

} // namespace

class CyclesModel : public QAbstractTableModel
{
public:
	enum Roles
	{
		StageRole = Qt::UserRole + 1,
		LabelRole,
		HighlightRole
	};

	explicit CyclesModel(Simulator* sim, QObject* parent = nullptr)
		: QAbstractTableModel(parent), sim_(sim)
	{
		veryStart_ = sim_->history()[0].start_cycle;
	}

	void refresh()
	{
		beginResetModel();
		veryStart_ = sim_->history()[0].start_cycle;
		endResetModel();
	}

	void setHighlight(const unsigned cycle, const WORD32 address)
	{
		highlighted_ = true;
		highlightCycle_ = cycle;
		highlightAddress_ = address;
	}

	void clearHighlight()
	{
		highlighted_ = false;
	}

	int rowCount(const QModelIndex&) const override
	{
		return static_cast<int>(sim_->history().entries());
	}

	int columnCount(const QModelIndex&) const override
	{
		const unsigned width = sim_->stats().cycles >= veryStart_
			? sim_->stats().cycles - veryStart_ : 1;
		return static_cast<int>(width);
	}

	QVariant data(const QModelIndex& index, const int role) const override
	{
		if (!index.isValid()) return QVariant();
		const int row = index.row();
		if (row < 0 || row >= static_cast<int>(sim_->history().entries()))
			return QVariant();

		const record& history = sim_->history()[row];
		if (sim_->stats().cycles < history.start_cycle)
			return QVariant();

		const int offset = static_cast<int>(history.start_cycle) -
		                   static_cast<int>(veryStart_) - 1;
		const int j = index.column() - offset;
		const int maxJ = static_cast<int>(sim_->stats().cycles - history.start_cycle);
		if (j < 0 || j > maxJ || j >= 500)
			return QVariant();

		const entry& cell = history.status[j];
		if (cell.stage == Stage::None)
			return QVariant();

		if (role == StageRole)
			return static_cast<int>(cell.stage);
		if (role == LabelRole || role == Qt::DisplayRole)
			return fromUtf8(cycleCellLabel(history, j));
		if (role == Qt::BackgroundRole)
			return cycleStageColor(cell.stage);
		if (role == HighlightRole)
			return highlighted_ &&
			       history.IR == highlightAddress_ &&
			       veryStart_ + static_cast<unsigned>(index.column()) + 1 == highlightCycle_;
		return QVariant();
	}

	QVariant headerData(const int section, const Qt::Orientation orientation, const int role) const override
	{
		if (orientation == Qt::Horizontal)
		{
			if (role == Qt::DisplayRole)
				return QString::number(veryStart_ + static_cast<unsigned>(section) + 1);
			if (role == Qt::TextAlignmentRole)
				return static_cast<int>(Qt::AlignCenter);
			if (role == Qt::FontRole)
				return monospaceFont(8);
			return QVariant();
		}

		if (role == Qt::DisplayRole)
		{
			if (section < 0 || section >= static_cast<int>(sim_->history().entries()))
				return QString();
			const unsigned index = sim_->history()[section].IR / 4;
			if (index < sim_->assembly().size())
			{
				const QString text = fromUtf8(sim_->assembly()[index]);
				if (!text.isEmpty()) return text;
			}
			return QString("0x%1").arg(sim_->history()[section].IR, 0, 16);
		}
		if (role == Qt::FontRole)
			return monospaceFont(9);
		if (role == Qt::TextAlignmentRole)
			return static_cast<int>(Qt::AlignLeft | Qt::AlignVCenter);
		return QVariant();
	}

	unsigned cycleForColumn(const int column) const
	{
		return veryStart_ + static_cast<unsigned>(column) + 1;
	}

private:
	Simulator* sim_;
	unsigned veryStart_ = 0;
	bool highlighted_ = false;
	unsigned highlightCycle_ = 0;
	WORD32 highlightAddress_ = 0;
};

class CyclesDelegate : public QStyledItemDelegate
{
public:
	using QStyledItemDelegate::QStyledItemDelegate;

	QSize sizeHint(const QStyleOptionViewItem&, const QModelIndex&) const override
	{
		return QSize(CycleColumnWidth, CycleRowHeight);
	}

	void paint(QPainter* painter, const QStyleOptionViewItem& option,
	           const QModelIndex& index) const override
	{
		const auto rect = option.rect;
		painter->fillRect(rect, Qt::white);

		const auto stage = static_cast<Stage>(index.data(CyclesModel::StageRole).toInt());
		if (stage == Stage::None) return;

		painter->fillRect(rect, cycleStageColor(stage));
		painter->setPen(Qt::black);
		painter->setBrush(Qt::NoBrush);
		painter->drawRect(QRectF(rect));

		const QString label = index.data(CyclesModel::LabelRole).toString();
		if (label.isEmpty()) return;

		QFont font = uiFont();
		font.setPixelSize(11);
		painter->setFont(font);
		painter->drawText(rect.adjusted(3, 0, -1, 0),
		                  Qt::AlignLeft | Qt::AlignVCenter, label);

		if (index.data(CyclesModel::HighlightRole).toBool())
		{
			painter->setPen(QPen(QColor(0, 0, 220), 2));
			painter->setBrush(Qt::NoBrush);
			painter->drawRect(rect.adjusted(1, 1, -2, -2));
		}
	}
};

CyclesView::CyclesView(Simulator* sim, QWidget* parent)
	: QTableView(parent),
	  sim_(sim),
	  model_(new CyclesModel(sim, this)),
	  cornerLabel_(new QLabel("Instrucción", this))
{
	QTableView::setModel(model_);
	setItemDelegate(new CyclesDelegate(this));
	setShowGrid(false);
	setWordWrap(false);
	setTextElideMode(Qt::ElideRight);
	setSelectionMode(QAbstractItemView::NoSelection);
	setEditTriggers(QAbstractItemView::NoEditTriggers);
	setAlternatingRowColors(false);
	setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
	setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
	setStyleSheet("QTableView { background: white; }");

	horizontalHeader()->setSectionResizeMode(QHeaderView::Fixed);
	horizontalHeader()->setDefaultSectionSize(CycleColumnWidth);
	horizontalHeader()->setMinimumSectionSize(CycleColumnWidth);
	horizontalHeader()->setSectionsClickable(false);
	horizontalHeader()->setFixedHeight(20);
	horizontalHeader()->setFont(monospaceFont(8));

	verticalHeader()->setSectionResizeMode(QHeaderView::Fixed);
	verticalHeader()->setDefaultSectionSize(CycleRowHeight);
	verticalHeader()->setMinimumSectionSize(CycleRowHeight);
	verticalHeader()->setSectionsClickable(false);
	verticalHeader()->setFixedWidth(190);
	verticalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
	verticalHeader()->setFont(monospaceFont(9));

	cornerLabel_->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
	cornerLabel_->setContentsMargins(4, 0, 0, 0);
	cornerLabel_->setStyleSheet(
		"QLabel { background: palette(button); color: palette(button-text);"
		" border-right: 1px solid palette(mid);"
		" border-bottom: 1px solid palette(mid); }");
	cornerLabel_->raise();

	connect(this, &QTableView::clicked, this, [this](const QModelIndex& index) {
		if (index.isValid())
			emit cycleSelected(model_->cycleForColumn(index.column()));
	});

	refresh(false);
}

unsigned CyclesView::cycleForColumn(const int column) const
{
	return model_->cycleForColumn(column);
}

void CyclesView::updateCorner() const {
	if (!cornerLabel_) return;
	cornerLabel_->setGeometry(0, 0, qMax(1, verticalHeader()->width()),
	                          qMax(1, horizontalHeader()->height()));
	cornerLabel_->raise();
}

void CyclesView::resizeEvent(QResizeEvent* event)
{
	QTableView::resizeEvent(event);
	updateCorner();
}

void CyclesView::showEvent(QShowEvent* event)
{
	QTableView::showEvent(event);
	updateCorner();
}

void CyclesView::refresh(const bool follow) const {
	const int oldH = horizontalScrollBar()->value();
	const int oldV = verticalScrollBar()->value();

	model_->refresh();
	for (int row = 0; row < model_->rowCount(QModelIndex()); ++row)
		verticalHeader()->resizeSection(row, CycleRowHeight);
	verticalHeader()->setDefaultSectionSize(CycleRowHeight);

	if (follow)
	{
		horizontalScrollBar()->setValue(horizontalScrollBar()->maximum());
		verticalScrollBar()->setValue(verticalScrollBar()->maximum());
	}
	else
	{
		horizontalScrollBar()->setValue(
			qMin(oldH, horizontalScrollBar()->maximum()));
		verticalScrollBar()->setValue(
			qMin(oldV, verticalScrollBar()->maximum()));
	}
	updateCorner();
}

void CyclesView::highlightEvent(const unsigned cycle, const WORD32 address)
{
	model_->setHighlight(cycle, address);
	viewport()->update();
}

void CyclesView::clearHighlight()
{
	model_->clearHighlight();
	viewport()->update();
}


} // namespace qtmips64
