// QtMips64: port portable a Qt6 de WinMIPS64.

#pragma once

#include "simulator.h"

#include <QMainWindow>
#include <QString>

class QAction;
class QLabel;
class QSlider;
class QDockWidget;
class QTabWidget;
class QTimer;

namespace qtmips64 {

class CodeView;
class EditorView;
class RegistersView;
class DataView;
class StatsView;
class PipelineView;
class CyclesView;
class IOView;
class EventLogView;

class MainWindow : public QMainWindow
{
	Q_OBJECT
public:
	explicit MainWindow(const QString& initialFile = QString(),
	                    QWidget* parent = nullptr);
	~MainWindow() override;

	void openFile(const QString& path);

protected:
	void closeEvent(QCloseEvent* event) override;
	void dragEnterEvent(QDragEnterEvent* event) override;
	void dropEvent(QDropEvent* event) override;

private:
	Simulator sim_;

	QTabWidget* centralTabs_ = nullptr;
	CodeView* codeView_ = nullptr;
	EditorView* editorView_ = nullptr;
	RegistersView* registersView_ = nullptr;
	DataView* dataView_ = nullptr;
	StatsView* statsView_ = nullptr;
	PipelineView* pipelineView_ = nullptr;
	CyclesView* cyclesView_ = nullptr;
	IOView* ioView_ = nullptr;
	EventLogView* eventLogView_ = nullptr;

	QDockWidget* registersDock_ = nullptr;
	QDockWidget* dataDock_ = nullptr;
	QDockWidget* statsDock_ = nullptr;
	QDockWidget* pipelineDock_ = nullptr;
	QDockWidget* cyclesDock_ = nullptr;
	QDockWidget* ioDock_ = nullptr;
	QDockWidget* eventLogDock_ = nullptr;

	QTimer* runTimer_ = nullptr;
	QLabel* cycleLabel_ = nullptr;
	QLabel* historyLabel_ = nullptr;
	QSlider* historySlider_ = nullptr;

	QAction* openAction_ = nullptr;
	QAction* saveAction_ = nullptr;
	QAction* assembleAction_ = nullptr;
	QAction* resetAction_ = nullptr;
	QAction* fullResetAction_ = nullptr;
	QAction* reloadAction_ = nullptr;
	QAction* exitAction_ = nullptr;
	QAction* backAction_ = nullptr;
	QAction* stepAction_ = nullptr;
	QAction* forwardAction_ = nullptr;
	QAction* multiAction_ = nullptr;
	QAction* runAction_ = nullptr;
	QAction* stopAction_ = nullptr;
	QAction* architectureAction_ = nullptr;
	QAction* multiStepAction_ = nullptr;
	QAction* forwardingAction_ = nullptr;
	QAction* btbAction_ = nullptr;
	QAction* delaySlotAction_ = nullptr;
	QAction* registerNumbersAction_ = nullptr;
	QAction* aboutAction_ = nullptr;

	bool running_ = false;
	bool stopRequested_ = false;
	bool autoResume_ = false;
	QString lastDir_;

	void createActions();
	void createMenus();
	void createViews();
	void createStatusBar();
	void loadSettings();
	void saveSettings() const;

	void openFileDialog();
	void loadFileInternal(const QString& path);
	void reloadFile();
	void resetMachine();
	void fullResetMachine();
	void configureArchitecture();
	void configureMultiStep();

	void stepBack();
	void stepOnce();
	void stepForward();
	void stepMulti();
	void startRun();
	void stopRun();
	void runTick();
	void finishRun(const QString& message);
	void handleInputReady();

	void toggleForwarding(bool enabled);
	void toggleDelaySlot(bool enabled);
	void toggleBranchTargetBuffer(bool enabled);
	void toggleRegisterNumbers(bool enabled);

	void refreshAll(bool followPc = false);
	void clearEventHighlight();
	void selectAddress(WORD32 address);
	void selectRegister(int reg);
	void selectRegisterProducer(int reg);
	void selectDataAddress(WORD32 address);
	void selectCycle(unsigned cycle);
	void refreshStatus();
	void syncActions() const;
	void updateTitle();
	void showError(const QString& text);
	void applyDefaultLayout();
	void applyPerspective(int perspective);

	enum class Perspective
	{
		Edition,
		Simulation,
		Pipeline,
		Io,
		Full
	};

	QDockWidget* addDock(const QString& title, QWidget* view,
	                     const QString& objectName);
};

} // namespace qtmips64
