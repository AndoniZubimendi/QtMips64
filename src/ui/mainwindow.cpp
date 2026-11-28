// QtMips64: port portable a Qt6 de WinMIPS64.
// WinMIPS64 original: Mike Scott y Andoni Zubimendi.

#include "mainwindow.h"

#include "dialogs.h"
#include "ui_utils.h"
#include "views/views.h"

#include <QAction>
#include <QApplication>
#include <QCloseEvent>
#include <QDir>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QInputDialog>
#include <QLabel>
#include <QMdiArea>
#include <QMdiSubWindow>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QMimeData>
#include <QSettings>
#include <QSignalBlocker>
#include <QStandardPaths>
#include <QStatusBar>
#include <QTimer>
#include <QUrl>

#include <filesystem>

namespace qtmips64 {

namespace {

std::filesystem::path toPath(const QString& text)
{
#ifdef Q_OS_WIN
	return std::filesystem::path(text.toStdWString());
#else
	return std::filesystem::path(text.toStdString());
#endif
}

QString fromPath(const std::filesystem::path& path)
{
#ifdef Q_OS_WIN
	return QString::fromStdWString(path.wstring());
#else
	return QString::fromStdString(path.string());
#endif
}

} // namespace

MainWindow::MainWindow(const QString& initialFile, QWidget* parent)
	: QMainWindow(parent)
{
	setAcceptDrops(true);
	setWindowTitle("QtMips64 - Simulador de Procesador MIPS64 (port de WinMIPS64)");
	resize(1360, 900);

	loadSettings();
	createActions();
	createViews();
	createMenus();
	createStatusBar();

	runTimer_ = new QTimer(this);
	runTimer_->setInterval(0);
	connect(runTimer_, &QTimer::timeout, this, &MainWindow::runTick);

	updateTitle();
	syncActions();
	refreshStatus();

	QSettings settings;
	if (settings.contains("window/geometry"))
		restoreGeometry(settings.value("window/geometry").toByteArray());
	if (settings.contains("window/state"))
		restoreState(settings.value("window/state").toByteArray());

	QString startupFile = initialFile;
	if (startupFile.isEmpty())
		startupFile = settings.value("startup/lastFile").toString();

	QTimer::singleShot(0, this, [this, startupFile]() {
		arrangeDefault();
		mdi_->setActiveSubWindow(codeWindow_);
		const QFileInfo startupInfo(startupFile);
		if (!startupFile.isEmpty() && startupInfo.exists() && startupInfo.isFile())
			loadFileInternal(startupFile);
		else
			refreshAll(true);
		codeView_->setFocus();
	});
}

MainWindow::~MainWindow() = default;

void MainWindow::loadSettings()
{
	QSettings settings;

	const int codeBits = qBound(8, settings.value("arch/codeBits", 10).toInt(), 13);
	const int dataBits = qBound(4, settings.value("arch/dataBits", 10).toInt(), 11);
	const int addLatency = qBound(2, settings.value("arch/addLatency", 4).toInt(), 8);
	const int mulLatency = qBound(2, settings.value("arch/mulLatency", 7).toInt(), 8);
	const int divLatency = qBound(10, settings.value("arch/divLatency", 24).toInt(), 30);

	sim_.setArchitecture(static_cast<unsigned>(codeBits),
	                     static_cast<unsigned>(dataBits),
	                     static_cast<unsigned>(addLatency),
	                     static_cast<unsigned>(mulLatency),
	                     static_cast<unsigned>(divLatency));

	sim_.setForwarding(settings.value("options/forwarding", true).toBool());
	sim_.setDelaySlot(settings.value("options/delaySlot", false).toBool());
	sim_.setBranchTargetBuffer(settings.value("options/btb", false).toBool());
	if (sim_.delaySlot() && sim_.branchTargetBuffer())
		sim_.setBranchTargetBuffer(false);
	sim_.setRegistersAsNumbers(settings.value("options/registerNumbers", false).toBool());
	sim_.setMultiSteps(qBound(2, settings.value("options/multi", 5).toInt(), 100000000));
	sim_.setStatusText("Listo");

	lastDir_ = settings.value("files/lastDir").toString();
	if (lastDir_.isEmpty())
		lastDir_ = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
	if (lastDir_.isEmpty())
		lastDir_ = QDir::homePath();
}

void MainWindow::createActions()
{
	auto makeAction = [this](const QString& text) {
		return new QAction(text, this);
	};

	openAction_ = makeAction("&Abrir...");
	openAction_->setShortcut(QKeySequence("Ctrl+O"));
	connect(openAction_, &QAction::triggered, this, &MainWindow::openFileDialog);

	resetAction_ = makeAction("&Resetear MIPS64");
	resetAction_->setShortcut(QKeySequence("Ctrl+R"));
	connect(resetAction_, &QAction::triggered, this, &MainWindow::resetMachine);

	fullResetAction_ = makeAction("Reset &Completo");
	fullResetAction_->setShortcut(QKeySequence("Ctrl+F"));
	connect(fullResetAction_, &QAction::triggered, this, &MainWindow::fullResetMachine);

	reloadAction_ = makeAction("Re&cargar");
	reloadAction_->setShortcut(QKeySequence(Qt::Key_F10));
	connect(reloadAction_, &QAction::triggered, this, &MainWindow::reloadFile);

	exitAction_ = makeAction("&Salir");
	exitAction_->setShortcut(QKeySequence("Ctrl+Q"));
	connect(exitAction_, &QAction::triggered, this, &QWidget::close);

	stepAction_ = makeAction("&Paso a Paso");
	stepAction_->setShortcut(QKeySequence(Qt::Key_F7));
	connect(stepAction_, &QAction::triggered, this, &MainWindow::stepOnce);

	multiAction_ = makeAction("Multi &Ciclo");
	multiAction_->setShortcut(QKeySequence(Qt::Key_F8));
	connect(multiAction_, &QAction::triggered, this, &MainWindow::stepMulti);

	runAction_ = makeAction("Ejecutar &Hasta");
	runAction_->setShortcut(QKeySequence(Qt::Key_F4));
	connect(runAction_, &QAction::triggered, this, &MainWindow::startRun);

	stopAction_ = makeAction("&Detener");
	stopAction_->setShortcut(QKeySequence(Qt::Key_F5));
	connect(stopAction_, &QAction::triggered, this, &MainWindow::stopRun);

	architectureAction_ = makeAction("&Arquitectura...");
	architectureAction_->setShortcut(QKeySequence("Ctrl+A"));
	connect(architectureAction_, &QAction::triggered, this, &MainWindow::configureArchitecture);

	multiStepAction_ = makeAction("Multi-P&aso...");
	multiStepAction_->setShortcut(QKeySequence("Ctrl+T"));
	connect(multiStepAction_, &QAction::triggered, this, &MainWindow::configureMultiStep);

	forwardingAction_ = makeAction("Activar &Forwarding");
	forwardingAction_->setCheckable(true);
	forwardingAction_->setChecked(sim_.forwarding());
	connect(forwardingAction_, &QAction::toggled, this, &MainWindow::toggleForwarding);

	btbAction_ = makeAction("Activar &Branch Target Buffer");
	btbAction_->setCheckable(true);
	btbAction_->setChecked(sim_.branchTargetBuffer());
	connect(btbAction_, &QAction::toggled, this, &MainWindow::toggleBranchTargetBuffer);

	delaySlotAction_ = makeAction("Activar &Delay Slot");
	delaySlotAction_->setCheckable(true);
	delaySlotAction_->setChecked(sim_.delaySlot());
	connect(delaySlotAction_, &QAction::toggled, this, &MainWindow::toggleDelaySlot);

	registerNumbersAction_ = makeAction("Activar &Registros como números");
	registerNumbersAction_->setCheckable(true);
	registerNumbersAction_->setChecked(sim_.registersAsNumbers());
	connect(registerNumbersAction_, &QAction::toggled, this, &MainWindow::toggleRegisterNumbers);

	aboutAction_ = makeAction("&Acerca de QtMips64...");
	connect(aboutAction_, &QAction::triggered, this, [this]() {
		QMessageBox::about(this, "Acerca de QtMips64",
			"<h3>QtMips64 1.1</h3>"
			"<p>Port portable a Qt6 del simulador educativo "
			"<b>WinMIPS64 1.60</b>.</p>"
			"<p><b>Proyecto original WinMIPS64</b><br>"
			"Mike Scott 2003-2013<br>"
			"Dublin, Ireland<br>mscott@indigo.ie<br>"
			"http://indigo.ie/~mscott</p>"
			"<p>Andoni Zubimendi 2014-2020<br>"
			"La Plata, Argentina<br>andoni.zubimendi@gmail.com<br>"
			"https://github.com/mcarrickscott/WinMIPS64</p>"
			"<p><b>QtMips64</b>: interfaz Qt6 y motor portable derivados del "
			"proyecto WinMIPS64.</p>"
			"<p>Licencia Apache 2.0.</p>");
	});
}

void MainWindow::createMenus()
{
	QMenu* fileMenu = menuBar()->addMenu("&Archivo");
	fileMenu->addAction(openAction_);
	fileMenu->addAction(resetAction_);
	fileMenu->addAction(fullResetAction_);
	fileMenu->addAction(reloadAction_);
	fileMenu->addSeparator();
	fileMenu->addAction(exitAction_);

	QMenu* executeMenu = menuBar()->addMenu("E&jecutar");
	executeMenu->addAction(stepAction_);
	executeMenu->addAction(multiAction_);
	executeMenu->addAction(runAction_);
	executeMenu->addAction(stopAction_);

	QMenu* configMenu = menuBar()->addMenu("&Configuración");
	configMenu->addAction(architectureAction_);
	configMenu->addAction(multiStepAction_);
	configMenu->addSeparator();
	configMenu->addAction(forwardingAction_);
	configMenu->addAction(btbAction_);
	configMenu->addAction(delaySlotAction_);
	configMenu->addAction(registerNumbersAction_);

	QMenu* windowMenu = menuBar()->addMenu("&Ventana");
	QAction* cascadeAction = windowMenu->addAction("&Cascada");
	connect(cascadeAction, &QAction::triggered, this, [this]() { mdi_->cascadeSubWindows(); });
	QAction* tileAction = windowMenu->addAction("&Mosaico");
	connect(tileAction, &QAction::triggered, this, [this]() { mdi_->tileSubWindows(); });
	QAction* arrangeAction = windowMenu->addAction("&Acomodar ventanas");
	connect(arrangeAction, &QAction::triggered, this, [this]() { mdi_->tileSubWindows(); });
	windowMenu->addSeparator();
	auto addViewAction = [this, windowMenu](const QString& text, QWidget* view, QMdiSubWindow* window) {
		QAction* action = windowMenu->addAction(text);
		connect(action, &QAction::triggered, this, [this, view, window]() { showView(view, window); });
	};
	addViewAction("&Código", codeView_, codeWindow_);
	addViewAction("&Registros", registersView_, registersWindow_);
	addViewAction("&Memoria de Datos", dataView_, dataWindow_);
	addViewAction("Estad&ísticas", statsView_, statsWindow_);
	addViewAction("&Pipeline", pipelineView_, pipelineWindow_);
	addViewAction("&Ciclos", cyclesView_, cyclesWindow_);
	addViewAction("&Instrucciones", instructionsView_, instructionsWindow_);
	addViewAction("&Terminal", ioView_, ioWindow_);

	QMenu* helpMenu = menuBar()->addMenu("A&yuda");
	helpMenu->addAction(aboutAction_);
}

QMdiSubWindow* MainWindow::addView(const QString& title, QWidget* view,
                                   int width, int height, bool visible)
{
	auto* window = new QMdiSubWindow;
	window->setWidget(view);
	window->setWindowTitle(title);
	window->setWindowIcon(windowIcon());
	window->setAttribute(Qt::WA_DeleteOnClose, false);
	window->setMinimumSize(200, 130);
	window->resize(width, height);
	mdi_->addSubWindow(window);
	if (visible)
		window->show();
	else
		window->hide();
	return window;
}

void MainWindow::createViews()
{
	mdi_ = new QMdiArea(this);
	mdi_->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
	mdi_->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
	setCentralWidget(mdi_);

	codeView_ = new CodeView(&sim_);
	registersView_ = new RegistersView(&sim_);
	dataView_ = new DataView(&sim_);
	statsView_ = new StatsView(&sim_);
	pipelineView_ = new PipelineView(&sim_);
	cyclesView_ = new CyclesView(&sim_);
	instructionsView_ = new InstructionsView(&sim_);
	ioView_ = new IOView(&sim_);

	statsWindow_ = addView("Estadísticas", statsView_, 360, 360, true);
	dataWindow_ = addView("Memoria de Datos", dataView_, 760, 420, true);
	registersWindow_ = addView("Registros", registersView_, 720, 560, true);
	pipelineWindow_ = addView("Pipeline", pipelineView_, 700, 560, true);
	cyclesWindow_ = addView("Ciclos", cyclesView_, 800, 320, true);
	codeWindow_ = addView("Código", codeView_, 780, 480, true);
	ioWindow_ = addView("Terminal", ioView_, 720, 520, true);
	instructionsWindow_ = addView("Instrucciones", instructionsView_, 700, 360, false);

	connect(codeView_, &CodeView::stateChanged, this, &MainWindow::refreshStatus);
	connect(registersView_, &RegistersView::stateChanged, this, &MainWindow::refreshStatus);
	connect(dataView_, &DataView::stateChanged, this, &MainWindow::refreshStatus);
	connect(ioView_, &IOView::inputReady, this, &MainWindow::handleInputReady);
	connect(ioView_, &IOView::inputChanged, this, [this]() {
		refreshStatus();
		syncActions();
	});
}

void MainWindow::arrangeDefault()
{
	const QRect area = mdi_->viewport()->rect();
	if (area.width() < 100 || area.height() < 100) return;

	const int gap = 4;
	const int leftWidth = static_cast<int>(area.width() * 0.27);
	const int centerWidth = static_cast<int>(area.width() * 0.40);
	const int rightWidth = area.width() - leftWidth - centerWidth - 2 * gap;
	const int leftHeight = (area.height() - gap) / 2;
	const int centerTop = static_cast<int>(area.height() * 0.64);
	const int rightTop = static_cast<int>(area.height() * 0.36);
	const int rightMiddle = static_cast<int>(area.height() * 0.30);

	auto place = [](QMdiSubWindow* w, int x, int y, int width, int height) {
		if (w) w->setGeometry(x, y, qMax(160, width), qMax(120, height));
	};

	place(ioWindow_, area.left(), area.top(), leftWidth, leftHeight);
	place(statsWindow_, area.left(), area.top() + leftHeight + gap,
	      leftWidth, area.height() - leftHeight - gap);

	place(codeWindow_, area.left() + leftWidth + gap, area.top(),
	      centerWidth, centerTop);
	place(registersWindow_, area.left() + leftWidth + gap,
	      area.top() + centerTop + gap, centerWidth, area.height() - centerTop - gap);

	const int rightX = area.left() + leftWidth + centerWidth + 2 * gap;
	place(dataWindow_, rightX, area.top(), rightWidth, rightTop);
	place(cyclesWindow_, rightX, area.top() + rightTop + gap,
	      rightWidth, rightMiddle);
	place(pipelineWindow_, rightX, area.top() + rightTop + rightMiddle + 2 * gap,
	      rightWidth, area.height() - rightTop - rightMiddle - 2 * gap);
}

void MainWindow::createStatusBar()
{
	statusBar()->showMessage("Listo");
	cycleLabel_ = new QLabel(this);
	statusBar()->addPermanentWidget(cycleLabel_);
}

void MainWindow::openFile(const QString& path)
{
	loadFileInternal(path);
}

void MainWindow::openFileDialog()
{
	if (running_ || sim_.waitingForInput()) return;

	const QString path = QFileDialog::getOpenFileName(
		this, "Abrir programa MIPS64", lastDir_,
		"Programas MIPS (*.s *.asm);;Todos los archivos (*)");
	if (path.isEmpty()) return;
	loadFileInternal(path);
}

void MainWindow::loadFileInternal(const QString& path)
{
	if (running_ || sim_.waitingForInput()) return;

	const QString absolutePath = QFileInfo(path).absoluteFilePath();
	std::string error;
	const int result = sim_.loadFile(toPath(absolutePath), &error);
	if (result != 0)
	{
		showError(fromUtf8(sim_.errorText().empty() ? error : sim_.errorText()));
		refreshAll(true);
		return;
	}

	lastDir_ = QFileInfo(absolutePath).absolutePath();
	QSettings settings;
	settings.setValue("files/lastDir", lastDir_);
	settings.setValue("startup/lastFile", absolutePath);
	settings.sync();

	refreshAll(true);
	codeWindow_->show();
	mdi_->setActiveSubWindow(codeWindow_);
	codeView_->setFocus();
}

void MainWindow::reloadFile()
{
	if (running_) return;
	if (sim_.lastFile().empty())
	{
		sim_.setStatusText("No hay archivo para recargar");
		refreshStatus();
		return;
	}

	std::string error;
	const int result = sim_.reload(&error);
	if (result != 0)
		showError(fromUtf8(sim_.errorText().empty() ? error : sim_.errorText()));
	refreshAll(true);
}

void MainWindow::resetMachine()
{
	if (running_) stopRun();
	sim_.reset();
	refreshAll(true);
}

void MainWindow::fullResetMachine()
{
	if (running_) stopRun();
	sim_.fullReset();
	refreshAll(true);
}

void MainWindow::configureArchitecture()
{
	if (running_) return;

	ArchitectureDialog dialog(this,
		bits(static_cast<int>(sim_.codeSize())),
		bits(static_cast<int>(sim_.dataSize())),
		static_cast<int>(sim_.addLatency()),
		static_cast<int>(sim_.mulLatency()),
		static_cast<int>(sim_.divLatency()));

	if (dialog.exec() != QDialog::Accepted) return;

	sim_.setArchitecture(static_cast<unsigned>(dialog.codeBits()),
	                     static_cast<unsigned>(dialog.dataBits()),
	                     static_cast<unsigned>(dialog.addLatency()),
	                     static_cast<unsigned>(dialog.mulLatency()),
	                     static_cast<unsigned>(dialog.divLatency()));

	if (!sim_.lastFile().empty())
	{
		std::string error;
		if (sim_.reload(&error) != 0)
			showError(fromUtf8(sim_.errorText().empty() ? error : sim_.errorText()));
	}

	QSettings settings;
	settings.setValue("arch/codeBits", dialog.codeBits());
	settings.setValue("arch/dataBits", dialog.dataBits());
	settings.setValue("arch/addLatency", dialog.addLatency());
	settings.setValue("arch/mulLatency", dialog.mulLatency());
	settings.setValue("arch/divLatency", dialog.divLatency());
	settings.setValue("options/forwarding", sim_.forwarding());
	settings.setValue("options/delaySlot", sim_.delaySlot());
	settings.setValue("options/btb", sim_.branchTargetBuffer());
	settings.sync();

	refreshAll(true);
}

void MainWindow::configureMultiStep()
{
	if (running_) return;
	bool ok = false;
	const int value = QInputDialog::getInt(this, "Multi-Ciclo", "Ciclos=",
	                                        sim_.multiSteps(), 2, 100000000, 1, &ok);
	if (!ok) return;
	sim_.setMultiSteps(value);
	QSettings settings;
	settings.setValue("options/multi", sim_.multiSteps());
}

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
		    (sim_.cpu().cstat[sim_.cpu().PC] & 1))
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

void MainWindow::stopRun()
{
	if (!running_) return;
	stopRequested_ = true;
	autoResume_ = false;
	runTimer_->stop();
	finishRun("Simulación detenida por el usuario");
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

void MainWindow::toggleForwarding(bool enabled)
{
	sim_.setForwarding(enabled);
	sim_.reset();
	QSettings settings;
	settings.setValue("options/forwarding", sim_.forwarding());
	refreshAll(true);
}

void MainWindow::toggleDelaySlot(bool enabled)
{
	sim_.setDelaySlot(enabled);
	if (enabled) sim_.setBranchTargetBuffer(false);
	sim_.reset();
	QSettings settings;
	settings.setValue("options/delaySlot", sim_.delaySlot());
	settings.setValue("options/btb", sim_.branchTargetBuffer());
	refreshAll(true);
}

void MainWindow::toggleBranchTargetBuffer(bool enabled)
{
	sim_.setBranchTargetBuffer(enabled);
	if (enabled) sim_.setDelaySlot(false);
	sim_.reset();
	QSettings settings;
	settings.setValue("options/btb", sim_.branchTargetBuffer());
	settings.setValue("options/delaySlot", sim_.delaySlot());
	refreshAll(true);
}

void MainWindow::toggleRegisterNumbers(bool enabled)
{
	sim_.setRegistersAsNumbers(enabled);
	QSettings settings;
	settings.setValue("options/registerNumbers", sim_.registersAsNumbers());
	refreshAll(true);
}

void MainWindow::refreshAll(bool followPc)
{
	codeView_->refresh(followPc);
	registersView_->refresh();
	dataView_->refresh();
	statsView_->refresh();
	pipelineView_->refresh();
	cyclesView_->refresh(followPc);
	instructionsView_->refresh(followPc);
	ioView_->refresh();

	updateTitle();
	syncActions();
	refreshStatus();
}

void MainWindow::refreshStatus()
{
	if (!sim_.statusText().empty())
		statusBar()->showMessage(fromUtf8(sim_.statusText()));
	if (cycleLabel_)
	{
		cycleLabel_->setText(QString("Ciclos: %1   PC: 0x%2")
			.arg(sim_.stats().cycles)
			.arg(sim_.cpu().PC, 0, 16));
	}
}

void MainWindow::syncActions()
{
	const bool busy = running_ || sim_.waitingForInput();
	const bool halted = sim_.halted();

	openAction_->setEnabled(!busy);
	resetAction_->setEnabled(!busy);
	fullResetAction_->setEnabled(!busy);
	reloadAction_->setEnabled(!busy);
	architectureAction_->setEnabled(!busy);
	multiStepAction_->setEnabled(!busy);
	stepAction_->setEnabled(!busy && !halted);
	multiAction_->setEnabled(!busy && !halted);
	runAction_->setEnabled(!busy && !halted);
	stopAction_->setEnabled(running_);

	{
		QSignalBlocker blocker(forwardingAction_);
		forwardingAction_->setChecked(sim_.forwarding());
	}
	{
		QSignalBlocker blocker(delaySlotAction_);
		delaySlotAction_->setChecked(sim_.delaySlot());
	}
	{
		QSignalBlocker blocker(btbAction_);
		btbAction_->setChecked(sim_.branchTargetBuffer());
	}
	{
		QSignalBlocker blocker(registerNumbersAction_);
		registerNumbersAction_->setChecked(sim_.registersAsNumbers());
	}

	forwardingAction_->setEnabled(!running_);
	delaySlotAction_->setEnabled(!running_ && !sim_.branchTargetBuffer());
	btbAction_->setEnabled(!running_ && !sim_.delaySlot());
	registerNumbersAction_->setEnabled(!running_);
}

void MainWindow::updateTitle()
{
	QString title = "QtMips64 - Simulador de Procesador MIPS64 (port de WinMIPS64)";
	if (!sim_.lastFile().empty())
		title += " - " + fromPath(sim_.lastFile());
	setWindowTitle(title);
}

void MainWindow::showError(const QString& text)
{
	QMessageBox::warning(this, "QtMips64",
	                     text.isEmpty() ? "Error desconocido." : text);
}

void MainWindow::showView(QWidget* view, QMdiSubWindow* window)
{
	Q_UNUSED(view);
	if (!window) return;
	window->show();
	window->raise();
	mdi_->setActiveSubWindow(window);
	window->widget()->setFocus();
}

void MainWindow::saveSettings()
{
	QSettings settings;
	settings.setValue("arch/codeBits", bits(static_cast<int>(sim_.codeSize())));
	settings.setValue("arch/dataBits", bits(static_cast<int>(sim_.dataSize())));
	settings.setValue("arch/addLatency", static_cast<int>(sim_.addLatency()));
	settings.setValue("arch/mulLatency", static_cast<int>(sim_.mulLatency()));
	settings.setValue("arch/divLatency", static_cast<int>(sim_.divLatency()));
	settings.setValue("options/forwarding", sim_.forwarding());
	settings.setValue("options/delaySlot", sim_.delaySlot());
	settings.setValue("options/btb", sim_.branchTargetBuffer());
	settings.setValue("options/registerNumbers", sim_.registersAsNumbers());
	settings.setValue("options/multi", sim_.multiSteps());
	settings.setValue("files/lastDir", lastDir_);
	settings.setValue("startup/lastFile", fromPath(sim_.lastFile()));
	settings.setValue("window/geometry", saveGeometry());
	settings.setValue("window/state", saveState());
	settings.sync();
}

void MainWindow::closeEvent(QCloseEvent* event)
{
	if (running_) stopRun();
	saveSettings();
	QMainWindow::closeEvent(event);
}

void MainWindow::dragEnterEvent(QDragEnterEvent* event)
{
	if (!event->mimeData()->hasUrls()) return;
	const QList<QUrl> urls = event->mimeData()->urls();
	if (urls.isEmpty()) return;
	const QString path = urls.first().toLocalFile();
	if (path.endsWith(".s", Qt::CaseInsensitive) ||
	    path.endsWith(".asm", Qt::CaseInsensitive))
		event->acceptProposedAction();
}

void MainWindow::dropEvent(QDropEvent* event)
{
	if (!event->mimeData()->hasUrls()) return;
	const QList<QUrl> urls = event->mimeData()->urls();
	if (urls.isEmpty()) return;
	const QString path = urls.first().toLocalFile();
	if (!path.isEmpty())
		loadFileInternal(path);
	event->acceptProposedAction();
}

} // namespace qtmips64
