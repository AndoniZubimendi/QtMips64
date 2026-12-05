// QtMips64: port portable a Qt6 de WinMIPS64.
// WinMIPS64 original: Mike Scott y Andoni Zubimendi.

#include "mainwindow.h"

#include "dialogs.h"
#include "packing.h"
#include "pipeline_internal.h"
#include "ui_utils.h"
#include "views/views.h"

#include <QAction>
#include <QCloseEvent>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QInputDialog>
#include <QLabel>
#include <QTabWidget>

#include <algorithm>
#include <QMessageBox>
#include <QMimeData>
#include <QSettings>
#include <QSignalBlocker>
#include <QSlider>
#include <QStatusBar>
#include <QTimer>
#include <QUrl>

namespace qtmips64 {

MainWindow::MainWindow(const QString& initialFile, QWidget* parent)
	: QMainWindow(parent)
{
	setAcceptDrops(true);
	setWindowTitle(tr("QtMips64 - MIPS64 Processor Simulator (port of WinMIPS64)"));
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

	const QSettings settings;
	if (settings.contains("window/geometry"))
		restoreGeometry(settings.value("window/geometry").toByteArray());
	bool layoutRestored = false;
	if (settings.contains("window/dockState"))
		layoutRestored = restoreState(settings.value("window/dockState").toByteArray());

	QString startupFile = initialFile;
	if (startupFile.isEmpty())
		startupFile = settings.value("startup/lastFile").toString();

	QTimer::singleShot(0, this, [this, startupFile, layoutRestored]() {
		if (!layoutRestored)
			applyDefaultLayout();
		centralTabs_->setCurrentWidget(codeView_);
		const QFileInfo startupInfo(startupFile);
		if (!startupFile.isEmpty() && startupInfo.exists() && startupInfo.isFile())
			loadFileInternal(startupFile);
		else
			refreshAll(true);
		codeView_->setFocus();
	});
}

MainWindow::~MainWindow() = default;

void MainWindow::openFile(const QString& path)
{
	loadFileInternal(path);
}

void MainWindow::openFileDialog()
{
	if (running_ || sim_.waitingForInput()) return;

	const QString path = QFileDialog::getOpenFileName(
		this, tr("Open MIPS64 Program"), lastDir_,
		tr("MIPS Programs (*.s *.asm);;All Files (*)"));
	if (path.isEmpty()) return;
	loadFileInternal(path);
}

void MainWindow::loadFileInternal(const QString& path)
{
	if (running_ || sim_.waitingForInput()) return;

	const QString absolutePath = QFileInfo(path).absoluteFilePath();
	std::string error;
	const LoadResult result = sim_.loadFile(toPath(absolutePath), &error);
	if (result != LoadResult::Success)
	{
		sim_.setStatusText(tr("Error loading file").toStdString());
		showError(fromUtf8(sim_.errorText().empty() ? error : sim_.errorText()));
		refreshAll(true);
		return;
	}

	sim_.setStatusText(tr("File loaded - %1").arg(absolutePath).toStdString());

	lastDir_ = QFileInfo(absolutePath).absolutePath();
	QSettings settings;
	settings.setValue("files/lastDir", lastDir_);
	settings.setValue("startup/lastFile", absolutePath);
	settings.sync();

	refreshAll(true);
	if (editorView_)
		editorView_->loadFromFile(absolutePath);
	clearEventHighlight();
	centralTabs_->setCurrentWidget(codeView_);
	codeView_->setFocus();
}

void MainWindow::reloadFile()
{
	if (running_) return;
	if (sim_.lastFile().empty())
	{
		sim_.setStatusText(tr("No file to reload").toStdString());
		refreshStatus();
		return;
	}

	std::string error;
	const LoadResult result = sim_.reload(&error);
	if (result != LoadResult::Success)
		showError(fromUtf8(sim_.errorText().empty() ? error : sim_.errorText()));
	refreshAll(true);
}

void MainWindow::resetMachine()
{
	if (running_) stopRun();
	sim_.reset();
	clearEventHighlight();
	refreshAll(true);
}

void MainWindow::fullResetMachine()
{
	if (running_) stopRun();
	sim_.fullReset();
	clearEventHighlight();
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
		if (sim_.reload(&error) != LoadResult::Success)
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
	const int value = QInputDialog::getInt(this, tr("Multi-Cycle"), tr("Cycles="),
	                                        sim_.multiSteps(), 2, 100000000, 1, &ok);
	if (!ok) return;
	sim_.setMultiSteps(value);
	QSettings settings;
	settings.setValue("options/multi", sim_.multiSteps());
}

void MainWindow::toggleForwarding(const bool enabled)
{
	sim_.setForwarding(enabled);
	sim_.reset();
	QSettings settings;
	settings.setValue("options/forwarding", sim_.forwarding());
	refreshAll(true);
}

void MainWindow::toggleDelaySlot(const bool enabled)
{
	sim_.setDelaySlot(enabled);
	if (enabled) sim_.setBranchTargetBuffer(false);
	sim_.reset();
	QSettings settings;
	settings.setValue("options/delaySlot", sim_.delaySlot());
	settings.setValue("options/btb", sim_.branchTargetBuffer());
	refreshAll(true);
}

void MainWindow::toggleBranchTargetBuffer(const bool enabled)
{
	sim_.setBranchTargetBuffer(enabled);
	if (enabled) sim_.setDelaySlot(false);
	sim_.reset();
	QSettings settings;
	settings.setValue("options/btb", sim_.branchTargetBuffer());
	settings.setValue("options/delaySlot", sim_.delaySlot());
	refreshAll(true);
}

void MainWindow::toggleRegisterNumbers(const bool enabled)
{
	sim_.setRegistersAsNumbers(enabled);
	QSettings settings;
	settings.setValue("options/registerNumbers", sim_.registersAsNumbers());
	refreshAll(true);
}

void MainWindow::refreshAll(const bool followPc)
{
	codeView_->refresh(followPc);
	if (editorView_) editorView_->highlightPipeline(&sim_);
	registersView_->refresh();
	dataView_->refresh();
	statsView_->refresh();
	pipelineView_->refresh();
	cyclesView_->refresh(followPc);
	ioView_->refresh();
	eventLogView_->refresh();

	updateTitle();
	syncActions();
	refreshStatus();
}

void MainWindow::clearEventHighlight()
{
	if (cyclesView_) cyclesView_->clearHighlight();
	if (codeView_) codeView_->clearEventHighlight();
	if (editorView_) editorView_->clearEventHighlight();
	if (registersView_) registersView_->clearHighlightedRegisters();
	if (dataView_) dataView_->clearHighlight();
}

void MainWindow::selectAddress(const WORD32 address)
{
	if (address >= sim_.codeSize()) return;
	codeView_->highlightEvent(address);
	editorView_->highlightEvent(address);

	instruction decoded{};
	parse(pack32(&sim_.cpu().code[address]), &decoded);
	std::vector<int> registers;
	const auto addRegister = [&registers](const int reg) {
		if (reg < 0) return;
		if (std::find(registers.begin(), registers.end(), reg) == registers.end())
			registers.push_back(reg);
	};
	addRegister(decoded.src1);
	addRegister(decoded.src2);
	addRegister(decoded.target);
	registersView_->setHighlightedRegisters(std::move(registers));

	const bool memoryAccess =
		decoded.type == InstructionType::Load ||
		decoded.type == InstructionType::Store ||
		decoded.type == InstructionType::FLoad ||
		decoded.type == InstructionType::FStore;
	if (memoryAccess && decoded.rs >= 0)
	{
		const WORD64 base = sim_.cpu().rreg[decoded.rs].val;
		const WORD64 offset = static_cast<SIGNED64>(decoded.Imm);
		dataView_->highlightAddress(static_cast<WORD32>(base + offset));
	}
	else
	{
		dataView_->clearHighlight();
	}
}

void MainWindow::selectDataAddress(const WORD32 address)
{
	dataView_->highlightAddress(address);
}

void MainWindow::selectRegister(const int reg)
{
	registersView_->setHighlightedRegisters(std::vector<int>{reg});
}

void MainWindow::selectRegisterProducer(const int reg)
{
	const Simulator::ProducerInfo producer = sim_.lastProducer(reg);
	if (!producer.found) return;
	selectAddress(producer.address);
	cyclesView_->highlightEvent(producer.cycle, producer.address);
	codeView_->centerOnAddress(producer.address);
	editorView_->centerOnAddress(producer.address);
}

void MainWindow::selectCycle(const unsigned cycle)
{
	if (running_ || sim_.waitingForInput()) return;
	clearEventHighlight();
	if (sim_.goToCycle(cycle))
		refreshAll(false);
}

void MainWindow::refreshStatus()
{
	if (!sim_.statusText().empty())
		statusBar()->showMessage(fromUtf8(sim_.statusText()));
	if (cycleLabel_)
	{
		cycleLabel_->setText(QString(tr("Cycles: %1   PC: 0x%2"))
			.arg(sim_.stats().cycles)
			.arg(sim_.cpu().PC, 0, 16));
	}
	if (historySlider_ && historyLabel_)
	{
		const int last = static_cast<int>(sim_.timeTravelSize()) - 1;
		QSignalBlocker blocker(historySlider_);
		historySlider_->setRange(0, qMax(0, last));
		historySlider_->setValue(static_cast<int>(sim_.timeTravelPosition()));
		historySlider_->setEnabled(!running_ && !sim_.waitingForInput() && last > 0);
		historyLabel_->setText(QString(tr("History: %1/%2"))
			.arg(sim_.stats().cycles)
			.arg(sim_.timeTravelLastCycle()));
	}
}

void MainWindow::syncActions() const {
	const bool busy = running_ || sim_.waitingForInput();
	if (editorView_)
		editorView_->setReadOnly(busy);
	const bool halted = sim_.halted();

	openAction_->setEnabled(!busy);
	if (assembleAction_) assembleAction_->setEnabled(!busy);
	resetAction_->setEnabled(!busy);
	fullResetAction_->setEnabled(!busy);
	reloadAction_->setEnabled(!busy);
	architectureAction_->setEnabled(!busy);
	multiStepAction_->setEnabled(!busy);
	backAction_->setEnabled(!busy && sim_.canStepBack());
	stepAction_->setEnabled(!busy && !halted);
	forwardAction_->setEnabled(!busy && sim_.canStepForward());
	multiAction_->setEnabled(!busy && !halted);
	runAction_->setEnabled(!busy && !halted);
	stopAction_->setEnabled(running_ || (sim_.waitingForInput() && autoResume_));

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
	QString title = tr("QtMips64 - MIPS64 Processor Simulator (port of WinMIPS64)");
	if (!sim_.lastFile().empty())
		title += " - " + fromPath(sim_.lastFile());
	setWindowTitle(title);
}

void MainWindow::showError(const QString& text)
{
	QMessageBox::warning(this, "QtMips64",
	                     text.isEmpty() ? tr("Unknown error.") : text);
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
