// QtMips64: port portable a Qt6 de WinMIPS64.
// WinMIPS64 original: Mike Scott y Andoni Zubimendi.

#include "mainwindow.h"

#include "views/views.h"

#include <QMdiSubWindow>
#include <QTimer>

namespace qtmips64 {

void MainWindow::stepOnce()
{
	if (running_ || sim_.halted()) return;
	sim_.setRestart(false);
	const int status = sim_.step(true);
	if (status == WAITING_FOR_INPUT)
	{
		autoResume_ = false;
		ioWindow_->show();
		ioView_->focusInput();
	}
	refreshAll(true);
}

void MainWindow::stepMulti()
{
	if (running_ || sim_.halted()) return;
	sim_.setRestart(false);
	const int status = sim_.stepMulti(sim_.multiSteps(), true);
	if (status == WAITING_FOR_INPUT)
	{
		autoResume_ = false;
		ioWindow_->show();
		ioView_->focusInput();
	}
	refreshAll(true);
}

void MainWindow::startRun()
{
	if (running_ || sim_.waitingForInput() || sim_.halted()) return;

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
	if (!running_) return;
	stopRequested_ = true;
	autoResume_ = false;
	runTimer_->stop();
	finishRun("Simulación detenida por el usuario");
}

void MainWindow::runTick()
{
	if (!running_) return;

	int status = 0;
	bool breakpoint = false;
	const int batch = 2000;

	for (int i = 0; i < batch && running_ && !stopRequested_; ++i)
	{
		status = sim_.step(false);
		if (status != 0) break;
		if (sim_.cpu().PC < sim_.codeSize() &&
		    (sim_.cpu().cstat[sim_.cpu().PC] & BreakpointFlag))
		{
			breakpoint = true;
			break;
		}
	}

	if (!running_) return;

	if (status == WAITING_FOR_INPUT)
	{
		sim_.setRestart(true);
		autoResume_ = true;
		finishRun(QString("Simulación detenida luego de %1 ciclos - Esperando Entrada")
			.arg(sim_.stats().cycles));
		ioWindow_->show();
		ioWindow_->raise();
		ioView_->focusInput();
	}
	else if (status == HALTED || sim_.halted())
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
