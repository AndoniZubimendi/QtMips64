// QtMips64: port portable a Qt6 de WinMIPS64.
// WinMIPS64 original: Mike Scott y Andoni Zubimendi.

#include "mainwindow.h"

#include "views/views.h"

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

QString registerLabel(const int reg)
{
	return reg < 32 ? QString("R%1").arg(reg)
	                : QString("F%1").arg(reg - 32);
}

QString formatOutcome(const StepOutcome& outcome)
{
	if (outcome.state == StepState::WaitingForInput)
		return "Esperando Entrada";

	QString text;
	for (const SimulationEvent& event : outcome.events)
	{
		switch (event.kind)
		{
		case SimulationEventKind::DataHazard:
			text += QString("  Atasco %1 en %2 (%3)")
				.arg(hazardName(event.status))
				.arg(dataUnitName(event.unit))
				.arg(registerLabel(event.reg));
			break;
		case SimulationEventKind::BranchTakenStall:
			text += "  Atasco Branch Taken";
			break;
		case SimulationEventKind::BranchMispredictionStall:
			text += "  Atasco Branch Misprediction";
			break;
		case SimulationEventKind::StructuralStall:
			text += QString("  Atasco Estructural en %1")
				.arg(structuralUnitName(event.unit));
			break;
		case SimulationEventKind::NoSuchCodeMemory:
			text += "  No existe esa dirección de código!";
			break;
		case SimulationEventKind::IntegerOverflow:
			text += "  Desbordamiento de número entero!";
			break;
		case SimulationEventKind::DivideByZero:
			text += "  División por Cero en DIV!";
			break;
		case SimulationEventKind::UninitializedMemory:
			text += "  Memoria no inicializada en MEM!";
			break;
		case SimulationEventKind::NoSuchDataMemory:
			text += "  No existe esa dirección de datos!";
			break;
		case SimulationEventKind::MisalignedMemory:
			text += "  Error Fatal - LOAD/STORE de memoria mal alineado!";
			break;
		}
	}

	if (!text.isEmpty()) return text;
	if (outcome.state == StepState::Halted) return "Simulación finalizada";
	return "Listo";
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
	sim_.setStatusText(formatOutcome(outcome).toStdString());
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
	sim_.setStatusText(formatOutcome(outcome).toStdString());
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
	sim_.setStatusText("Ejecutando Simulación");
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
	finishRun("Simulación detenida por el usuario");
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
		finishRun(QString("Simulación detenida luego de %1 ciclos - Esperando Entrada")
			.arg(sim_.stats().cycles));
		ioDock_->show();
		ioDock_->raise();
		ioView_->focusInput();
	}
	else if (outcome.state == StepState::Halted || sim_.halted())
	{
		autoResume_ = false;
		finishRun(QString("Simulación finalizada luego de %1 ciclos").arg(sim_.stats().cycles));
	}
	else if (breakpoint)
	{
		autoResume_ = false;
		finishRun(QString("Break-Point alcanzado luego de %1 ciclos").arg(sim_.stats().cycles));
	}
	else if (stopRequested_)
	{
		autoResume_ = false;
		finishRun("Simulación detenida por el usuario");
	}
	else
	{
		sim_.setStatusText("Ejecutando Simulación");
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
