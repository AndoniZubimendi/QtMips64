// QtMips64: port portable a Qt6 de WinMIPS64.
// WinMIPS64 original: Mike Scott y Andoni Zubimendi.

#include "mainwindow.h"

#include "dialogs.h"
#include "packing.h"
#include "ui_utils.h"
#include "views/views.h"

#include <QAction>
#include <QDir>
#include <QKeySequence>
#include <QLabel>
#include <QMdiArea>
#include <QMdiSubWindow>
#include <QFileDialog>
#include <QRegularExpression>
#include <filesystem>
#include <QFileInfo>
#include <QIcon>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QSettings>
#include <QStandardPaths>
#include <QStatusBar>
#include <QStyle>
#include <QToolBar>
#include <QWidget>

namespace qtmips64 {

void MainWindow::loadSettings()
{
	const QSettings settings;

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
	auto themeIcon = [this](const char* name, const QStyle::StandardPixmap fallback) {
		return QIcon::fromTheme(QString::fromLatin1(name), style()->standardIcon(fallback));
	};

	openAction_ = makeAction("&Abrir...");
	openAction_->setIcon(themeIcon("document-open", QStyle::SP_DialogOpenButton));
	openAction_->setShortcut(QKeySequence("Ctrl+O"));
	connect(openAction_, &QAction::triggered, this, &MainWindow::openFileDialog);

	saveAction_ = makeAction("&Guardar");
	saveAction_->setIcon(themeIcon("document-save", QStyle::SP_DialogSaveButton));
	saveAction_->setShortcut(QKeySequence("Ctrl+S"));
	connect(saveAction_, &QAction::triggered, this, [this]() {
		if (!editorView_) return;
		QString path = editorView_->filePath();
		if (path.isEmpty())
		{
			path = QFileDialog::getSaveFileName(this, "Guardar programa MIPS64",
				lastDir_, "Programas MIPS (*.s *.asm);;Todos los archivos (*)");
			if (path.isEmpty()) return;
		}
		if (editorView_->saveToFile(path))
		{
			lastDir_ = QFileInfo(path).absolutePath();
			QSettings settings;
			settings.setValue("files/lastDir", lastDir_);
		}
	});

	assembleAction_ = makeAction("&Ensamblar");
	assembleAction_->setIcon(themeIcon("run-build", QStyle::SP_FileDialogDetailedView));
	assembleAction_->setShortcut(QKeySequence("Ctrl+E"));
	connect(assembleAction_, &QAction::triggered, this, [this]() {
		if (running_ || sim_.waitingForInput() || !editorView_) return;
		std::string error;
		const QString path = editorView_->filePath();
		const LoadResult result = sim_.loadText(
			editorView_->toPlainText().toStdString(),
			path.isEmpty() ? std::filesystem::path{} : std::filesystem::path(path.toStdString()),
			&error);
		if (result != LoadResult::Success)
		{
			const QString message = QString::fromStdString(error.empty() ? sim_.errorText() : error);
			showError(message);
			static const QRegularExpression re(QStringLiteral("línea (\\d+)"));
			const auto match = re.match(message);
			if (match.hasMatch())
				editorView_->setErrorLine(match.captured(1).toInt());
		}
		else
		{
			editorView_->clearErrorLine();
		}
		refreshAll(true);
		codeWindow_->show();
		mdi_->setActiveSubWindow(codeWindow_);
	});

	resetAction_ = makeAction("&Resetear MIPS64");
	resetAction_->setIcon(themeIcon("view-refresh", QStyle::SP_BrowserReload));
	resetAction_->setShortcut(QKeySequence("Ctrl+R"));
	connect(resetAction_, &QAction::triggered, this, &MainWindow::resetMachine);

	fullResetAction_ = makeAction("Reset &Completo");
	fullResetAction_->setIcon(themeIcon("edit-clear", QStyle::SP_DialogResetButton));
	fullResetAction_->setShortcut(QKeySequence("Ctrl+F"));
	connect(fullResetAction_, &QAction::triggered, this, &MainWindow::fullResetMachine);

	reloadAction_ = makeAction("Re&cargar");
	reloadAction_->setIcon(themeIcon("document-revert", QStyle::SP_BrowserReload));
	reloadAction_->setShortcut(QKeySequence(Qt::Key_F10));
	connect(reloadAction_, &QAction::triggered, this, &MainWindow::reloadFile);

	exitAction_ = makeAction("&Salir");
	exitAction_->setShortcut(QKeySequence("Ctrl+Q"));
	connect(exitAction_, &QAction::triggered, this, &QWidget::close);

	stepAction_ = makeAction("&Paso a Paso");
	stepAction_->setIcon(themeIcon("go-next", QStyle::SP_MediaSkipForward));
	stepAction_->setShortcut(QKeySequence(Qt::Key_F7));
	connect(stepAction_, &QAction::triggered, this, &MainWindow::stepOnce);

	multiAction_ = makeAction("Multi &Ciclo");
	multiAction_->setIcon(themeIcon("media-seek-forward", QStyle::SP_MediaSeekForward));
	multiAction_->setShortcut(QKeySequence(Qt::Key_F8));
	connect(multiAction_, &QAction::triggered, this, &MainWindow::stepMulti);

	runAction_ = makeAction("Ejecutar &Hasta");
	runAction_->setIcon(themeIcon("media-playback-start", QStyle::SP_MediaPlay));
	runAction_->setShortcut(QKeySequence(Qt::Key_F4));
	connect(runAction_, &QAction::triggered, this, &MainWindow::startRun);

	stopAction_ = makeAction("&Detener");
	stopAction_->setIcon(themeIcon("media-playback-stop", QStyle::SP_MediaStop));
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
	const auto cascadeAction = windowMenu->addAction("&Cascada");
	connect(cascadeAction, &QAction::triggered, this, [this]() { mdi_->cascadeSubWindows(); });
	const auto tileAction = windowMenu->addAction("&Mosaico");
	connect(tileAction, &QAction::triggered, this, [this]() { mdi_->tileSubWindows(); });
	const QAction* arrangeAction = windowMenu->addAction("&Acomodar ventanas");
	connect(arrangeAction, &QAction::triggered, this, [this]() { mdi_->tileSubWindows(); });
	windowMenu->addSeparator();
	auto addViewAction = [this, windowMenu](const QString& text, QWidget* view, QMdiSubWindow* window) {
		const QAction* action = windowMenu->addAction(text);
		connect(action, &QAction::triggered, this, [this, view, window]() { showView(view, window); });
	};
	addViewAction("&Código", codeView_, codeWindow_);
	addViewAction("&Editor", editorView_, editorWindow_);
	addViewAction("&Registros", registersView_, registersWindow_);
	addViewAction("&Memoria de Datos", dataView_, dataWindow_);
	addViewAction("Estad&ísticas", statsView_, statsWindow_);
	addViewAction("&Pipeline", pipelineView_, pipelineWindow_);
	addViewAction("&Ciclos", cyclesView_, cyclesWindow_);
	addViewAction("&Instrucciones", instructionsView_, instructionsWindow_);
	addViewAction("&Terminal", ioView_, ioWindow_);

	QMenu* helpMenu = menuBar()->addMenu("A&yuda");
	helpMenu->addAction(aboutAction_);

	QToolBar* toolBar = addToolBar("Herramientas");
	toolBar->setMovable(false);
	toolBar->setIconSize(QSize(20, 20));
	toolBar->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
	toolBar->addAction(openAction_);
	toolBar->addAction(saveAction_);
	toolBar->addAction(assembleAction_);
	toolBar->addSeparator();
	toolBar->addAction(stepAction_);
	toolBar->addAction(multiAction_);
	toolBar->addAction(runAction_);
	toolBar->addAction(stopAction_);
	toolBar->addSeparator();
	toolBar->addAction(resetAction_);
}
QMdiSubWindow* MainWindow::addView(const QString& title, QWidget* view,
                                   const int width, const int height, const bool visible) const {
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
	editorView_ = new EditorView(&sim_, this);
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
	editorWindow_ = addView("Editor", editorView_, 780, 480, true);
	ioWindow_ = addView("Terminal", ioView_, 720, 520, true);
	instructionsWindow_ = addView("Instrucciones", instructionsView_, 700, 360, false);

	connect(codeView_, &CodeView::stateChanged, this, &MainWindow::refreshStatus);
	connect(editorView_, &EditorView::stateChanged, this, [this]() { refreshAll(true); });
	connect(editorView_, &EditorView::validationChanged, this, [this](const QString& message) {
		if (running_ || sim_.waitingForInput()) return;
		if (message.isEmpty())
			refreshStatus();
		else
			statusBar()->showMessage(message);
	});
	connect(registersView_, &RegistersView::stateChanged, this, &MainWindow::refreshStatus);
	connect(dataView_, &DataView::stateChanged, this, &MainWindow::refreshStatus);
	connect(ioView_, &IOView::inputReady, this, &MainWindow::handleInputReady);
	connect(ioView_, &IOView::inputChanged, this, [this]() {
		refreshStatus();
		syncActions();
	});
}
void MainWindow::arrangeDefault() const {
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

	auto place = [](QMdiSubWindow* w, const int x, const int y, const int width, const int height) {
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
void MainWindow::showView(const QWidget* view, QMdiSubWindow* window) const {
	Q_UNUSED(view);
	if (!window) return;
	window->show();
	window->raise();
	mdi_->setActiveSubWindow(window);
	window->widget()->setFocus();
}
void MainWindow::saveSettings() const {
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

} // namespace qtmips64
