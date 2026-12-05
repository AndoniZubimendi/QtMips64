// QtMips64 - port portable a Qt6 de WinMIPS64.
#include "views.h"

#include "event_log.h"
#include "register_names.h"
#include "simulator.h"

#include <QAbstractTableModel>
#include <QCoreApplication>
#include <QCheckBox>
#include <QColor>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QPushButton>
#include <QScrollBar>
#include <QTableView>
#include <QVBoxLayout>

#include <vector>

namespace qtmips64 {

namespace {

QString unitName(const PipelineUnit unit)
{
	switch (unit)
	{
	case PipelineUnit::Id: return "ID";
	case PipelineUnit::Ex: return "EX";
	case PipelineUnit::Add: return "ADD";
	case PipelineUnit::Mul: return "MUL";
	case PipelineUnit::Div: return "DIV";
	case PipelineUnit::Mem: return "MEM";
	}
	return QString();
}

QString hazardName(const PipelineStatus status)
{
	switch (status)
	{
	case PipelineStatus::Raw: return "RAW";
	case PipelineStatus::Waw: return "WAW";
	case PipelineStatus::War: return "WAR";
	default: return QCoreApplication::translate("EventLog", "Stall");
	}
}

QString registerName(const int reg, const bool registersAsNumbers)
{
	if (reg < 0) return QString();
	if (reg >= 32) return QString("F%1").arg(reg - 32);
	if (registersAsNumbers) return QString("R%1").arg(reg);

	char buffer[32];
	qtmips64::registerName(reg, buffer, false);
	QString name = QString::fromLatin1(buffer).trimmed();
	if (name.endsWith(QLatin1Char('=')))
	{
		name.chop(1);
		name = name.trimmed();
	}
	return name;
}

QString eventType(const SimulationEvent& event)
{
	switch (event.kind)
	{
	case SimulationEventKind::DataHazard: return hazardName(event.status);
	case SimulationEventKind::BranchTakenStall: return "BTS";
	case SimulationEventKind::BranchMispredictionStall: return "BMS";
	case SimulationEventKind::StructuralStall: return QCoreApplication::translate("EventLog", "Structural");
	case SimulationEventKind::NoSuchCodeMemory: return QCoreApplication::translate("EventLog", "Error");
	case SimulationEventKind::IntegerOverflow: return QCoreApplication::translate("EventLog", "Error");
	case SimulationEventKind::DivideByZero: return QCoreApplication::translate("EventLog", "Error");
	case SimulationEventKind::UninitializedMemory: return QCoreApplication::translate("EventLog", "Error");
	case SimulationEventKind::NoSuchDataMemory: return QCoreApplication::translate("EventLog", "Error");
	case SimulationEventKind::MisalignedMemory: return QCoreApplication::translate("EventLog", "Error");
	case SimulationEventKind::UnpredictableDelaySlot: return QCoreApplication::translate("EventLog", "Error");
	case SimulationEventKind::UnpredictableDivision: return QCoreApplication::translate("EventLog", "Error");
	}
	return QCoreApplication::translate("EventLog", "Event");
}

QString eventDetail(const SimulationEvent& event)
{
	switch (event.kind)
	{
	case SimulationEventKind::DataHazard: return QCoreApplication::translate("EventLog", "Data hazard");
	case SimulationEventKind::BranchTakenStall: return QCoreApplication::translate("EventLog", "Branch taken");
	case SimulationEventKind::BranchMispredictionStall: return QCoreApplication::translate("EventLog", "Misprediction");
	case SimulationEventKind::StructuralStall: return QCoreApplication::translate("EventLog", "Resource busy");
	case SimulationEventKind::NoSuchCodeMemory: return QCoreApplication::translate("EventLog", "No such code address");
	case SimulationEventKind::IntegerOverflow: return QCoreApplication::translate("EventLog", "Integer overflow");
	case SimulationEventKind::DivideByZero: return QCoreApplication::translate("EventLog", "Division by zero");
	case SimulationEventKind::UninitializedMemory: return QCoreApplication::translate("EventLog", "Uninitialized memory");
	case SimulationEventKind::NoSuchDataMemory: return QCoreApplication::translate("EventLog", "No such data address");
	case SimulationEventKind::MisalignedMemory: return QCoreApplication::translate("EventLog", "Misaligned memory access");
	case SimulationEventKind::UnpredictableDelaySlot: return QCoreApplication::translate("EventLog", "Control transfer in delay slot (UNPREDICTABLE)");
	case SimulationEventKind::UnpredictableDivision: return QCoreApplication::translate("EventLog", "Integer division by zero (UNPREDICTABLE)");
	}
	return QString();
}

QColor eventColor(const SimulationEventKind kind)
{
	switch (kind)
	{
	case SimulationEventKind::DataHazard: return QColor(255, 225, 225);
	case SimulationEventKind::BranchTakenStall:
	case SimulationEventKind::BranchMispredictionStall: return QColor(225, 238, 255);
	case SimulationEventKind::StructuralStall: return QColor(255, 240, 210);
	case SimulationEventKind::UnpredictableDelaySlot:
	case SimulationEventKind::UnpredictableDivision: return QColor(255, 180, 180);
	default: return QColor(255, 210, 210);
	}
}

} // namespace

class EventLogModel : public QAbstractTableModel
{
public:
	struct Row
	{
		unsigned cycle = 0;
		WORD32 address = 0;
		QString type;
		QString unit;
		QString reg;
		QString detail;
		QColor color;
	};

	explicit EventLogModel(QObject* parent = nullptr)
		: QAbstractTableModel(parent)
	{
	}

	void setRows(std::vector<Row> rows)
	{
		beginResetModel();
		rows_ = std::move(rows);
		endResetModel();
	}

	int rowCount(const QModelIndex& parent = QModelIndex()) const override
	{
		return parent.isValid() ? 0 : static_cast<int>(rows_.size());
	}

	int columnCount(const QModelIndex& parent = QModelIndex()) const override
	{
		return parent.isValid() ? 0 : 5;
	}

	QVariant data(const QModelIndex& index, const int role) const override
	{
		if (!index.isValid() || index.row() < 0 ||
		    index.row() >= static_cast<int>(rows_.size()))
			return {};
		const Row& row = rows_[static_cast<std::size_t>(index.row())];
		if (role == Qt::DisplayRole)
		{
			switch (index.column())
			{
			case 0: return row.cycle;
			case 1: return row.type;
			case 2: return row.unit;
			case 3: return row.reg;
			case 4: return row.detail;
			}
		}
		if (role == Qt::BackgroundRole)
			return row.color;
		if (role == Qt::UserRole + 1)
			return row.address;
		return {};
	}

	QVariant headerData(const int section, const Qt::Orientation orientation,
	                    const int role) const override
	{
		if (role != Qt::DisplayRole || orientation != Qt::Horizontal)
			return {};
		switch (section)
		{
		case 0: return QCoreApplication::translate("EventLog", "Cycle");
		case 1: return QCoreApplication::translate("EventLog", "Type");
		case 2: return QCoreApplication::translate("EventLog", "Unit");
		case 3: return QCoreApplication::translate("EventLog", "Register");
		case 4: return QCoreApplication::translate("EventLog", "Detail");
		}
		return {};
	}

private:
	std::vector<Row> rows_;
};

EventLogView::EventLogView(Simulator* sim, QWidget* parent)
	: QWidget(parent), sim_(sim), model_(new EventLogModel(this))
{
	table_ = new QTableView(this);
	table_->setModel(model_);
	table_->setSelectionBehavior(QAbstractItemView::SelectRows);
	table_->setSelectionMode(QAbstractItemView::SingleSelection);
	table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
	table_->setAlternatingRowColors(true);
	table_->verticalHeader()->setVisible(false);
	table_->horizontalHeader()->setStretchLastSection(true);
	table_->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);

	hazardsFilter_ = new QCheckBox(QCoreApplication::translate("EventLog", "Hazards"), this);
	hazardsFilter_->setChecked(true);
	branchesFilter_ = new QCheckBox(QCoreApplication::translate("EventLog", "Branches"), this);
	branchesFilter_->setChecked(true);
	structuralFilter_ = new QCheckBox(QCoreApplication::translate("EventLog", "Structural"), this);
	structuralFilter_->setChecked(true);
	errorsFilter_ = new QCheckBox(QCoreApplication::translate("EventLog", "Errors"), this);
	errorsFilter_->setChecked(true);
	clearButton_ = new QPushButton(QCoreApplication::translate("EventLog", "Clear"), this);

	auto* filters = new QHBoxLayout;
	filters->addWidget(hazardsFilter_);
	filters->addWidget(branchesFilter_);
	filters->addWidget(structuralFilter_);
	filters->addWidget(errorsFilter_);
	filters->addStretch();
	filters->addWidget(clearButton_);

	auto* layout = new QVBoxLayout(this);
	layout->setContentsMargins(4, 4, 4, 4);
	layout->addLayout(filters);
	layout->addWidget(table_);

	const auto refresh = [this]() { this->refresh(); };
	connect(hazardsFilter_, &QCheckBox::toggled, this, refresh);
	connect(branchesFilter_, &QCheckBox::toggled, this, refresh);
	connect(structuralFilter_, &QCheckBox::toggled, this, refresh);
	connect(errorsFilter_, &QCheckBox::toggled, this, refresh);
	connect(clearButton_, &QPushButton::clicked, this, [this]() {
		sim_->eventLog().reset();
		this->refresh();
	});
	connect(table_, &QTableView::doubleClicked, this, [this](const QModelIndex& index) {
		const QVariant address = model_->data(index, Qt::UserRole + 1);
		const QVariant cycle = model_->data(index.siblingAtColumn(0), Qt::DisplayRole);
		if (address.isValid())
			emit eventActivated(cycle.toUInt(), static_cast<WORD32>(address.toUInt()));
	});
}

bool EventLogView::filtersEnabled(const SimulationEventKind kind) const
{
	switch (kind)
	{
	case SimulationEventKind::DataHazard:
		return hazardsFilter_->isChecked();
	case SimulationEventKind::BranchTakenStall:
	case SimulationEventKind::BranchMispredictionStall:
		return branchesFilter_->isChecked();
	case SimulationEventKind::StructuralStall:
		return structuralFilter_->isChecked();
	default:
		return errorsFilter_->isChecked();
	}
}

void EventLogView::refresh()
{
	std::vector<EventLogModel::Row> rows;
	const unsigned currentCycle = sim_->stats().cycles;
	for (const LoggedEvent& entry : sim_->eventLog().entries())
	{
		if (entry.cycle > currentCycle) continue;
		if (!filtersEnabled(entry.event.kind)) continue;
		EventLogModel::Row row;
		row.cycle = entry.cycle;
		row.address = entry.address;
		row.type = eventType(entry.event);
		row.unit = unitName(entry.event.unit);
		row.reg = registerName(entry.event.reg, sim_->registersAsNumbers());
		row.detail = eventDetail(entry.event);
		row.color = eventColor(entry.event.kind);
		rows.push_back(std::move(row));
	}
	model_->setRows(std::move(rows));
	table_->scrollToBottom();
}

} // namespace qtmips64
