// QtMips64: port portable a Qt6 de WinMIPS64.
// WinMIPS64 original: Mike Scott y Andoni Zubimendi.

#include "mainwindow.h"

#include "register_names.h"
#include "views/views.h"

#include <QCoreApplication>
#include <QDockWidget>
#include <QTimer>

namespace qtmips64 {

namespace {

QString dataUnitName(const PipelineUnit unit)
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

QString structuralUnitName(const PipelineUnit unit)
{
	switch (unit)
	{
	case PipelineUnit::Ex: return "EX";
	case PipelineUnit::Div: return "FP-DIV";
	case PipelineUnit::Mul: return "FP-MUL";
	case PipelineUnit::Add: return "FP-ADD";
	default: return dataUnitName(unit);
	}
}

QString hazardName(const PipelineStatus status)
{
	switch (status)
	{
	case PipelineStatus::Raw: return "Raw";
	case PipelineStatus::Waw: return "Waw";
	case PipelineStatus::War: return "War";
	default: return QString();
	}
}

QString registerLabel(const int reg, const bool registersAsNumbers)
{
	if (reg >= 32)
		return QString("F%1").arg(reg - 32);
	if (registersAsNumbers)
		return QString("R%1").arg(reg);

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

QString formatOutcome(const StepOutcome& outcome, const Simulator& sim)
{
	if (outcome.state == StepState::WaitingForInput)
		return QCoreApplication::translate("MainWindow", "Waiting for input");

	QString text;
	for (const SimulationEvent& event : outcome.events)
	{
		switch (event.kind)
		{
		case SimulationEventKind::DataHazard:
			text += QString("  " + QCoreApplication::translate("MainWindow", "Hazard %1 in %2 (%3)"))
				.arg(hazardName(event.status))
				.arg(dataUnitName(event.unit))
				.arg(registerLabel(event.reg, sim.registersAsNumbers()));
			break;
		case SimulationEventKind::BranchTakenStall:
			text += "  " + QCoreApplication::translate("MainWindow", "Branch Taken Stall");
			break;
		case SimulationEventKind::BranchMispredictionStall:
			text += "  " + QCoreApplication::translate("MainWindow", "Branch Misprediction Stall");
			break;
		case SimulationEventKind::StructuralStall:
			text += QString("  " + QCoreApplication::translate("MainWindow", "Structural Stall in %1"))
				.arg(structuralUnitName(event.unit));
			break;
		case SimulationEventKind::NoSuchCodeMemory:
			text += "  " + QCoreApplication::translate("MainWindow", "That code address does not exist!");
			break;
		case SimulationEventKind::IntegerOverflow:
			text += "  " + QCoreApplication::translate("MainWindow", "Integer overflow!");
			break;
		case SimulationEventKind::DivideByZero:
			text += "  " + QCoreApplication::translate("MainWindow", "Division by zero in DIV!");
			break;
		case SimulationEventKind::UninitializedMemory:
			text += "  " + QCoreApplication::translate("MainWindow", "Uninitialized memory in MEM!");
			break;
		case SimulationEventKind::NoSuchDataMemory:
			text += "  " + QCoreApplication::translate("MainWindow", "That data address does not exist!");
			break;
		case SimulationEventKind::MisalignedMemory:
			text += "  " + QCoreApplication::translate("MainWindow", "Fatal Error - misaligned LOAD/STORE memory!");
			break;
		case SimulationEventKind::UnpredictableDelaySlot:
			text += "  " + QCoreApplication::translate("MainWindow", "Control transfer in delay slot is not allowed (UNPREDICTABLE)!");
			break;
		case SimulationEventKind::UnpredictableDivision:
			text += "  " + QCoreApplication::translate("MainWindow", "Integer division by zero is UNPREDICTABLE!");
			break;
		}
	}

	if (!text.isEmpty()) return text;
	if (outcome.state == StepState::Halted) return QCoreApplication::translate("MainWindow", "Simulation finished");
	return QCoreApplication::translate("MainWindow", "Ready");
}

bool isFatalEvent(const SimulationEventKind kind)
{
	switch (kind)
	{
	case SimulationEventKind::NoSuchCodeMemory:
	case SimulationEventKind::IntegerOverflow:
	case SimulationEventKind::UnpredictableDelaySlot:
	case SimulationEventKind::UnpredictableDivision:
	case SimulationEventKind::NoSuchDataMemory:
	case SimulationEventKind::MisalignedMemory:
		return true;
	default:
		return false;
	}
}

} // namespace

void MainWindow::stepBack()
{
	if (running_ || sim_.waitingForInput()) return;
	if (!sim_.canStepBack()) return;
	clearEventHighlight();
	sim_.stepBack();
	refreshAll(true);
}

void MainWindow::stepOnce()
{
	if (running_ || sim_.halted()) return;
	clearEventHighlight();
	sim_.setRestart(false);
	const StepOutcome outcome = sim_.step();
	sim_.setStatusText(formatOutcome(outcome, sim_).toStdString());
	if (outcome.state == StepState::WaitingForInput)
	{
		autoResume_ = false;
		ioDock_->show();
		ioView_->focusInput();
	}
	refreshAll(true);
}

void MainWindow::stepForward()
{
	if (running_ || sim_.waitingForInput()) return;
	if (!sim_.canStepForward()) return;
	clearEventHighlight();
	sim_.stepForward();
	refreshAll(true);
}

void MainWindow::stepMulti()
{
	if (running_ || sim_.halted()) return;
	clearEventHighlight();
	sim_.setRestart(false);
	const StepOutcome outcome = sim_.stepMulti(sim_.multiSteps());
	sim_.setStatusText(formatOutcome(outcome, sim_).toStdString());
	if (outcome.state == StepState::WaitingForInput)
	{
		autoResume_ = false;
		ioDock_->show();
		ioView_->focusInput();
	}
	refreshAll(true);
}

void MainWindow::startRun()
{
	if (running_ || sim_.waitingForInput() || sim_.halted()) return;

	clearEventHighlight();
	running_ = true;
	stopRequested_ = false;
	autoResume_ = true;
	sim_.setSimulationRunning(true);
	sim_.setRestart(false);
	sim_.setStatusText(tr("Running simulation").toStdString());
	syncActions();
	refreshStatus();
	runTimer_->start(0);
}

void MainWindow::stopRun()
{
	if (!running_ && !sim_.waitingForInput()) return;
	stopRequested_ = true;
	autoResume_ = false;
	sim_.setRestart(false);
	runTimer_->stop();
	finishRun(tr("Simulation stopped by user"));
}

void MainWindow::runTick()
{
	if (!running_) return;

	StepOutcome outcome;
	bool breakpoint = false;
	const int batch = 2000;

	for (int i = 0; i < batch && running_ && !stopRequested_; ++i)
	{
		outcome = sim_.step();
		if (outcome.state != StepState::Running) break;
		if (sim_.cpu().PC < sim_.codeSize() &&
		    (sim_.cpu().cstat[sim_.cpu().PC] & BreakpointFlag))
		{
			breakpoint = true;
			break;
		}
	}

	if (!running_) return;

	if (outcome.state == StepState::WaitingForInput)
	{
		sim_.setRestart(true);
		autoResume_ = true;
		finishRun(QString(tr("Simulation stopped after %1 cycles - Waiting for input"))
			.arg(sim_.stats().cycles));
		ioDock_->show();
		ioDock_->raise();
		ioView_->focusInput();
	}
	else if (outcome.state == StepState::Halted || sim_.halted())
	{
		autoResume_ = false;
		bool fatalEvent = false;
		for (const SimulationEvent& event : outcome.events)
		{
			if (isFatalEvent(event.kind))
				fatalEvent = true;
		}
		finishRun(fatalEvent
			? formatOutcome(outcome, sim_)
			: QString(tr("Simulation finished after %1 cycles")).arg(sim_.stats().cycles));
	}
	else if (breakpoint)
	{
		autoResume_ = false;
		finishRun(QString(tr("Breakpoint reached after %1 cycles")).arg(sim_.stats().cycles));
	}
	else if (stopRequested_)
	{
		autoResume_ = false;
		finishRun(tr("Simulation stopped by user"));
	}
	else
	{
		sim_.setStatusText(tr("Running simulation").toStdString());
		refreshAll(true);
	}
}

void MainWindow::finishRun(const QString& message)
{
	running_ = false;
	sim_.setSimulationRunning(false);
	runTimer_->stop();
	sim_.setStatusText(message.toStdString());
	refreshAll(true);
}

void MainWindow::handleInputReady()
{
	if (autoResume_ && !running_)
		startRun();
	else
		refreshAll(true);
}

} // namespace qtmips64
