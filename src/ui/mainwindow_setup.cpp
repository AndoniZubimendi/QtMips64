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
#include <QDockWidget>
#include <QTabWidget>
#include <QFileDialog>
#include <QRegularExpression>
#include <filesystem>
#include <QFileInfo>
#include <QIcon>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QLocale>
#include <QSettings>
#include <QSlider>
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
	sim_.setStatusText(tr("Ready").toStdString());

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

	openAction_ = makeAction(tr("&Open..."));
	openAction_->setIcon(themeIcon("document-open", QStyle::SP_DialogOpenButton));
	openAction_->setShortcut(QKeySequence("Ctrl+O"));
	connect(openAction_, &QAction::triggered, this, &MainWindow::openFileDialog);

	saveAction_ = makeAction(tr("&Save"));
	saveAction_->setIcon(themeIcon("document-save", QStyle::SP_DialogSaveButton));
	saveAction_->setShortcut(QKeySequence("Ctrl+S"));
	connect(saveAction_, &QAction::triggered, this, [this]() {
		if (!editorView_) return;
		QString path = editorView_->filePath();
		if (path.isEmpty())
		{
			path = QFileDialog::getSaveFileName(this, tr("Save MIPS64 Program"),
				lastDir_, tr("MIPS Programs (*.s *.asm);;All Files (*)"));
			if (path.isEmpty()) return;
		}
		if (editorView_->saveToFile(path))
		{
			lastDir_ = QFileInfo(path).absolutePath();
			QSettings settings;
			settings.setValue("files/lastDir", lastDir_);
		}
	});

	assembleAction_ = makeAction(tr("&Assemble"));
	assembleAction_->setIcon(themeIcon("run-build", QStyle::SP_FileDialogDetailedView));
	assembleAction_->setShortcut(QKeySequence("Ctrl+E"));
	connect(assembleAction_, &QAction::triggered, this, [this]() {
		if (running_ || sim_.waitingForInput() || !editorView_) return;
		clearEventHighlight();
		std::string error;
		const QString path = editorView_->filePath();
		const LoadResult result = sim_.loadText(
			editorView_->toPlainText().toStdString(),
			path.isEmpty() ? std::filesystem::path{} : std::filesystem::path(path.toStdString()),
			&error);
		if (result != LoadResult::Success)
		{
			sim_.setStatusText(tr("Error loading text").toStdString());
			const QString message = QString::fromStdString(error.empty() ? sim_.errorText() : error);
			showError(message);
			static const QRegularExpression re(QStringLiteral("line (\\d+)"));
			const auto match = re.match(message);
			if (match.hasMatch())
				editorView_->setErrorLine(match.captured(1).toInt());
		}
		else
		{
			sim_.setStatusText(path.isEmpty()
				? tr("Text loaded").toStdString()
				: tr("File loaded - %1").arg(path).toStdString());
			editorView_->clearErrorLine();
		}
		refreshAll(true);
		centralTabs_->setCurrentWidget(codeView_);
		codeView_->setFocus();
	});

	resetAction_ = makeAction(tr("&Reset MIPS64"));
	resetAction_->setIcon(themeIcon("view-refresh", QStyle::SP_BrowserReload));
	resetAction_->setShortcut(QKeySequence("Ctrl+R"));
	connect(resetAction_, &QAction::triggered, this, &MainWindow::resetMachine);

	fullResetAction_ = makeAction(tr("Complete &Reset"));
	fullResetAction_->setIcon(themeIcon("edit-clear", QStyle::SP_DialogResetButton));
	fullResetAction_->setShortcut(QKeySequence("Ctrl+F"));
	connect(fullResetAction_, &QAction::triggered, this, &MainWindow::fullResetMachine);

	reloadAction_ = makeAction(tr("Re&load"));
	reloadAction_->setIcon(themeIcon("document-revert", QStyle::SP_BrowserReload));
	reloadAction_->setShortcut(QKeySequence(Qt::Key_F10));
	connect(reloadAction_, &QAction::triggered, this, &MainWindow::reloadFile);

	exitAction_ = makeAction(tr("&Exit"));
	exitAction_->setShortcut(QKeySequence("Ctrl+Q"));
	connect(exitAction_, &QAction::triggered, this, &QWidget::close);

	backAction_ = makeAction(tr("&Step Back"));
	backAction_->setIcon(themeIcon("go-previous", QStyle::SP_MediaSkipBackward));
	backAction_->setShortcut(QKeySequence("Shift+F7"));
	connect(backAction_, &QAction::triggered, this, &MainWindow::stepBack);

	stepAction_ = makeAction(tr("Step &By Step"));
	stepAction_->setIcon(themeIcon("go-next", QStyle::SP_MediaSkipForward));
	stepAction_->setShortcut(QKeySequence(Qt::Key_F7));
	connect(stepAction_, &QAction::triggered, this, &MainWindow::stepOnce);

	forwardAction_ = makeAction(tr("Advance &Cycle"));
	forwardAction_->setIcon(themeIcon("go-next", QStyle::SP_MediaSkipForward));
	forwardAction_->setShortcut(QKeySequence("Shift+F8"));
	connect(forwardAction_, &QAction::triggered, this, &MainWindow::stepForward);

	multiAction_ = makeAction(tr("Multi &Cycle"));
	multiAction_->setIcon(themeIcon("media-seek-forward", QStyle::SP_MediaSeekForward));
	multiAction_->setShortcut(QKeySequence(Qt::Key_F8));
	connect(multiAction_, &QAction::triggered, this, &MainWindow::stepMulti);

	runAction_ = makeAction(tr("Run &Until"));
	runAction_->setIcon(themeIcon("media-playback-start", QStyle::SP_MediaPlay));
	runAction_->setShortcut(QKeySequence(Qt::Key_F4));
	connect(runAction_, &QAction::triggered, this, &MainWindow::startRun);

	stopAction_ = makeAction(tr("&Stop"));
	stopAction_->setIcon(themeIcon("media-playback-stop", QStyle::SP_MediaStop));
	stopAction_->setShortcut(QKeySequence(Qt::Key_F5));
	connect(stopAction_, &QAction::triggered, this, &MainWindow::stopRun);

	architectureAction_ = makeAction(tr("&Architecture..."));
	architectureAction_->setShortcut(QKeySequence("Ctrl+A"));
	connect(architectureAction_, &QAction::triggered, this, &MainWindow::configureArchitecture);

	multiStepAction_ = makeAction(tr("Multi-&Step..."));
	multiStepAction_->setShortcut(QKeySequence("Ctrl+T"));
	connect(multiStepAction_, &QAction::triggered, this, &MainWindow::configureMultiStep);

	forwardingAction_ = makeAction(tr("Enable &Forwarding"));
	forwardingAction_->setCheckable(true);
	forwardingAction_->setChecked(sim_.forwarding());
	connect(forwardingAction_, &QAction::toggled, this, &MainWindow::toggleForwarding);

	btbAction_ = makeAction(tr("Enable &Branch Target Buffer"));
	btbAction_->setCheckable(true);
	btbAction_->setChecked(sim_.branchTargetBuffer());
	connect(btbAction_, &QAction::toggled, this, &MainWindow::toggleBranchTargetBuffer);

	delaySlotAction_ = makeAction(tr("Enable &Delay Slot"));
	delaySlotAction_->setCheckable(true);
	delaySlotAction_->setChecked(sim_.delaySlot());
	connect(delaySlotAction_, &QAction::toggled, this, &MainWindow::toggleDelaySlot);

	registerNumbersAction_ = makeAction(tr("Show &Registers as Numbers"));
	registerNumbersAction_->setCheckable(true);
	registerNumbersAction_->setChecked(sim_.registersAsNumbers());
	connect(registerNumbersAction_, &QAction::toggled, this, &MainWindow::toggleRegisterNumbers);

	aboutAction_ = makeAction(tr("&About QtMips64..."));
	connect(aboutAction_, &QAction::triggered, this, [this]() {
		QMessageBox::about(this, tr("About QtMips64"),
			tr("<h3>QtMips64 1.5</h3>"
			"<p>Portable Qt6 port of the educational simulator "
			"<b>WinMIPS64 1.60</b>.</p>"
			"<p><b>Original WinMIPS64 project</b><br>"
			"Mike Scott 2003-2013<br>"
			"Dublin, Ireland<br>mscott@indigo.ie<br>"
			"http://indigo.ie/~mscott</p>"
			"<p>Andoni Zubimendi 2014-2020<br>"
			"La Plata, Argentina<br>andoni.zubimendi@gmail.com<br>"
			"https://github.com/mcarrickscott/WinMIPS64</p>"
			"<p><b>QtMips64</b>: Qt6 interface and portable engine derived from the "
			"WinMIPS64 project.</p>"
			"<p>License: Apache 2.0.</p>"));
	});
}
void MainWindow::createMenus()
{
	QMenu* fileMenu = menuBar()->addMenu(tr("&File"));
	fileMenu->addAction(openAction_);
	fileMenu->addAction(resetAction_);
	fileMenu->addAction(fullResetAction_);
	fileMenu->addAction(reloadAction_);
	fileMenu->addSeparator();
	fileMenu->addAction(exitAction_);

	QMenu* executeMenu = menuBar()->addMenu(tr("E&xecute"));
	executeMenu->addAction(backAction_);
	executeMenu->addAction(stepAction_);
	executeMenu->addAction(forwardAction_);
	executeMenu->addAction(multiAction_);
	executeMenu->addAction(runAction_);
	executeMenu->addAction(stopAction_);

	QMenu* configMenu = menuBar()->addMenu(tr("&Configuration"));
	configMenu->addAction(architectureAction_);
	configMenu->addAction(multiStepAction_);
	configMenu->addSeparator();
	configMenu->addAction(forwardingAction_);
	configMenu->addAction(btbAction_);
	configMenu->addAction(delaySlotAction_);
	configMenu->addAction(registerNumbersAction_);
	configMenu->addSeparator();

	QMenu* languageMenu = configMenu->addMenu(tr("&Language"));
	auto addLanguage = [this, languageMenu](const QString& code, const QString& label) {
		QAction* action = languageMenu->addAction(label);
		action->setCheckable(true);
		QSettings settings;
		action->setChecked(settings.value("ui/language", QLocale::system().name().section('_', 0, 0)).toString() == code);
		connect(action, &QAction::triggered, this, [code]() {
			QSettings settings;
			settings.setValue("ui/language", code);
			QMessageBox::information(nullptr, tr("Language"),
				tr("Language changed. Restart the application to apply it."));
		});
	};
	addLanguage("en", tr("English"));
	addLanguage("es", tr("Español"));
	addLanguage("zh", tr("Chinese"));

	QMenu* viewMenu = menuBar()->addMenu(tr("&View"));

	QMenu* layoutMenu = viewMenu->addMenu(tr("&Layout"));
	auto addPerspective = [this, layoutMenu](const QString& text, const Perspective perspective) {
		QAction* action = layoutMenu->addAction(text);
		connect(action, &QAction::triggered, this, [this, perspective]() {
			applyPerspective(static_cast<int>(perspective));
		});
	};
	addPerspective(tr("&Editing"), Perspective::Edition);
	addPerspective(tr("&Simulation"), Perspective::Simulation);
	addPerspective(tr("&Pipeline"), Perspective::Pipeline);
	addPerspective(tr("I/&O"), Perspective::Io);
	addPerspective(tr("&Complete"), Perspective::Full);

	QAction* restoreLayout = viewMenu->addAction(tr("&Restore default view"));
	connect(restoreLayout, &QAction::triggered, this, [this]() { applyDefaultLayout(); });

	viewMenu->addSeparator();
	QAction* centralCode = viewMenu->addAction(tr("&Code"));
	connect(centralCode, &QAction::triggered, this, [this]() {
		if (!centralTabs_) return;
		centralTabs_->setCurrentWidget(codeView_);
		codeView_->setFocus();
	});
	QAction* centralEditor = viewMenu->addAction(tr("&Editor"));
	connect(centralEditor, &QAction::triggered, this, [this]() {
		if (!centralTabs_) return;
		centralTabs_->setCurrentWidget(editorView_);
		editorView_->setFocus();
	});
	viewMenu->addSeparator();
	viewMenu->addAction(registersDock_->toggleViewAction());
	viewMenu->addAction(dataDock_->toggleViewAction());
	viewMenu->addAction(statsDock_->toggleViewAction());
	viewMenu->addAction(pipelineDock_->toggleViewAction());
	viewMenu->addAction(cyclesDock_->toggleViewAction());
	viewMenu->addAction(ioDock_->toggleViewAction());
	viewMenu->addAction(eventLogDock_->toggleViewAction());

	QMenu* helpMenu = menuBar()->addMenu(tr("&Help"));
	helpMenu->addAction(aboutAction_);

	QToolBar* toolBar = addToolBar(tr("Tools"));
	toolBar->setObjectName("toolBarMain");
	toolBar->setMovable(false);
	toolBar->setIconSize(QSize(20, 20));
	toolBar->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
	toolBar->addAction(openAction_);
	toolBar->addAction(saveAction_);
	toolBar->addAction(assembleAction_);
	toolBar->addSeparator();
	toolBar->addAction(backAction_);
	toolBar->addAction(stepAction_);
	toolBar->addAction(forwardAction_);
	toolBar->addAction(multiAction_);
	toolBar->addAction(runAction_);
	toolBar->addAction(stopAction_);
	toolBar->addSeparator();
	toolBar->addAction(resetAction_);
}

QDockWidget* MainWindow::addDock(const QString& title, QWidget* view,
                                 const QString& objectName)
{
	auto* dock = new QDockWidget(title, this);
	dock->setObjectName(objectName);
	dock->setWidget(view);
	dock->setWindowIcon(windowIcon());
	dock->setFeatures(QDockWidget::DockWidgetClosable |
	                  QDockWidget::DockWidgetMovable |
	                  QDockWidget::DockWidgetFloatable);
	dock->setAllowedAreas(Qt::AllDockWidgetAreas);
	return dock;
}

void MainWindow::createViews()
{
	centralTabs_ = new QTabWidget(this);
	centralTabs_->setDocumentMode(true);

	codeView_ = new CodeView(&sim_);
	editorView_ = new EditorView(&sim_, this);
	centralTabs_->addTab(codeView_, tr("Code"));
	centralTabs_->addTab(editorView_, tr("Editor"));
	setCentralWidget(centralTabs_);

	registersView_ = new RegistersView(&sim_);
	dataView_ = new DataView(&sim_);
	statsView_ = new StatsView(&sim_);
	pipelineView_ = new PipelineView(&sim_);
	cyclesView_ = new CyclesView(&sim_);
	ioView_ = new IOView(&sim_);
	eventLogView_ = new EventLogView(&sim_, this);

	registersDock_ = addDock(tr("Registers"), registersView_, "dockRegisters");
	dataDock_ = addDock(tr("Data Memory"), dataView_, "dockData");
	statsDock_ = addDock(tr("Statistics"), statsView_, "dockStats");
	pipelineDock_ = addDock(tr("Pipeline"), pipelineView_, "dockPipeline");
	cyclesDock_ = addDock(tr("Cycles"), cyclesView_, "dockCycles");
	ioDock_ = addDock(tr("Terminal"), ioView_, "dockIo");
	eventLogDock_ = addDock(tr("Events"), eventLogView_, "dockEventLog");

	addDockWidget(Qt::LeftDockWidgetArea, registersDock_);
	addDockWidget(Qt::LeftDockWidgetArea, statsDock_);
	addDockWidget(Qt::RightDockWidgetArea, dataDock_);
	addDockWidget(Qt::RightDockWidgetArea, ioDock_);
	addDockWidget(Qt::RightDockWidgetArea, eventLogDock_);
	addDockWidget(Qt::BottomDockWidgetArea, cyclesDock_);
	addDockWidget(Qt::BottomDockWidgetArea, pipelineDock_);

	connect(codeView_, &CodeView::stateChanged, this, &MainWindow::refreshStatus);
	connect(codeView_, &CodeView::addressSelected, this, &MainWindow::selectAddress);
	connect(editorView_, &EditorView::addressSelected, this, &MainWindow::selectAddress);
	connect(registersView_, &RegistersView::registerSelected, this, &MainWindow::selectRegister);
	connect(registersView_, &RegistersView::registerActivated, this, &MainWindow::selectRegisterProducer);
	connect(cyclesView_, &CyclesView::cycleSelected, this, &MainWindow::selectCycle);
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
	connect(dataView_, &DataView::addressSelected, this, &MainWindow::selectDataAddress);
	connect(ioView_, &IOView::inputReady, this, &MainWindow::handleInputReady);
	connect(ioView_, &IOView::inputChanged, this, [this]() {
		refreshStatus();
		syncActions();
	});
	connect(eventLogView_, &EventLogView::eventActivated, this,
	        [this](const unsigned cycle, const WORD32 address) {
		cyclesView_->highlightEvent(cycle, address);
		selectAddress(address);
		codeView_->centerOnAddress(address);
		editorView_->centerOnAddress(address);
	});
}

void MainWindow::applyDefaultLayout()
{
	if (!centralTabs_) return;

	addDockWidget(Qt::LeftDockWidgetArea, registersDock_);
	addDockWidget(Qt::LeftDockWidgetArea, statsDock_);
	splitDockWidget(registersDock_, statsDock_, Qt::Vertical);

	addDockWidget(Qt::RightDockWidgetArea, dataDock_);
	addDockWidget(Qt::RightDockWidgetArea, ioDock_);
	addDockWidget(Qt::RightDockWidgetArea, eventLogDock_);
	splitDockWidget(dataDock_, ioDock_, Qt::Vertical);
	tabifyDockWidget(ioDock_, pipelineDock_);
	tabifyDockWidget(pipelineDock_, eventLogDock_);
	pipelineDock_->raise();

	addDockWidget(Qt::BottomDockWidgetArea, cyclesDock_);
	cyclesDock_->raise();

	registersDock_->show();
	statsDock_->show();
	dataDock_->show();
	ioDock_->show();
	eventLogDock_->show();
	cyclesDock_->show();
	pipelineDock_->show();

	resizeDocks({registersDock_, dataDock_}, {280, 380}, Qt::Horizontal);
	resizeDocks({cyclesDock_}, {250}, Qt::Vertical);
	centralTabs_->setCurrentWidget(codeView_);
}

void MainWindow::applyPerspective(const int perspective)
{
	applyDefaultLayout();

	switch (static_cast<Perspective>(perspective))
	{
	case Perspective::Edition:
		statsDock_->hide();
		dataDock_->hide();
		registersDock_->hide();
		cyclesDock_->hide();
		pipelineDock_->hide();
		eventLogDock_->hide();
		addDockWidget(Qt::BottomDockWidgetArea, ioDock_);
		ioDock_->show();
		ioDock_->raise();
		centralTabs_->setCurrentWidget(editorView_);
		break;
	case Perspective::Simulation:
		statsDock_->hide();
		registersDock_->show();
		dataDock_->show();
		cyclesDock_->show();
		ioDock_->show();
		pipelineDock_->show();
		eventLogDock_->show();
		pipelineDock_->raise();
		centralTabs_->setCurrentWidget(codeView_);
		break;
	case Perspective::Pipeline:
		registersDock_->hide();
		dataDock_->hide();
		statsDock_->show();
		cyclesDock_->show();
		ioDock_->show();
		pipelineDock_->show();
		eventLogDock_->show();
		pipelineDock_->raise();
		centralTabs_->setCurrentWidget(codeView_);
		break;
	case Perspective::Io:
		statsDock_->hide();
		cyclesDock_->hide();
		registersDock_->show();
		dataDock_->show();
		ioDock_->show();
		pipelineDock_->show();
		eventLogDock_->show();
		ioDock_->raise();
		centralTabs_->setCurrentWidget(codeView_);
		break;
	case Perspective::Full:
		break;
	}
}

void MainWindow::createStatusBar()
{
	statusBar()->showMessage(tr("Ready"));
	historyLabel_ = new QLabel(tr("History: 0/0"), this);
	historySlider_ = new QSlider(Qt::Horizontal, this);
	historySlider_->setRange(0, 0);
	historySlider_->setFixedWidth(180);
	historySlider_->setToolTip(tr("Position in cycle history"));
	historySlider_->setEnabled(false);
	cycleLabel_ = new QLabel(this);
	statusBar()->addPermanentWidget(historyLabel_);
	statusBar()->addPermanentWidget(historySlider_);
	statusBar()->addPermanentWidget(cycleLabel_);

	connect(historySlider_, &QSlider::valueChanged, this, [this](const int value) {
		if (running_ || sim_.waitingForInput()) return;
		if (value < 0 ||
		    value == static_cast<int>(sim_.timeTravelPosition()))
			return;
		clearEventHighlight();
		sim_.goToSnapshot(static_cast<std::size_t>(value));
		refreshAll(false);
	});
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
	settings.setValue("window/dockState", saveState());
	settings.sync();
}

} // namespace qtmips64
