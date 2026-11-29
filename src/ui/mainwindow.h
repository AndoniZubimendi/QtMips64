// QtMips64: port portable a Qt6 de WinMIPS64.

#pragma once

#include "simulator.h"

#include <QMainWindow>
#include <QString>

class QAction;
class QLabel;
class QMdiArea;
class QMdiSubWindow;
class QTimer;

namespace qtmips64 {

class CodeView;
class EditorView;
class RegistersView;
class DataView;
class StatsView;
class PipelineView;
class CyclesView;
class InstructionsView;
class IOView;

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

	QMdiArea* mdi_ = nullptr;
	CodeView* codeView_ = nullptr;
	EditorView* editorView_ = nullptr;
	RegistersView* registersView_ = nullptr;
	DataView* dataView_ = nullptr;
	StatsView* statsView_ = nullptr;
	PipelineView* pipelineView_ = nullptr;
	CyclesView* cyclesView_ = nullptr;
	InstructionsView* instructionsView_ = nullptr;
	IOView* ioView_ = nullptr;

	QMdiSubWindow* codeWindow_ = nullptr;
	QMdiSubWindow* editorWindow_ = nullptr;
	QMdiSubWindow* registersWindow_ = nullptr;
	QMdiSubWindow* dataWindow_ = nullptr;
	QMdiSubWindow* statsWindow_ = nullptr;
	QMdiSubWindow* pipelineWindow_ = nullptr;
	QMdiSubWindow* cyclesWindow_ = nullptr;
	QMdiSubWindow* instructionsWindow_ = nullptr;
	QMdiSubWindow* ioWindow_ = nullptr;

	QTimer* runTimer_ = nullptr;
	QLabel* cycleLabel_ = nullptr;

	QAction* openAction_ = nullptr;
	QAction* saveAction_ = nullptr;
	QAction* assembleAction_ = nullptr;
	QAction* resetAction_ = nullptr;
	QAction* fullResetAction_ = nullptr;
	QAction* reloadAction_ = nullptr;
	QAction* exitAction_ = nullptr;
	QAction* stepAction_ = nullptr;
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
	void arrangeDefault() const;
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

	void stepOnce();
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
	void refreshStatus();
	void syncActions() const;
	void updateTitle();
	void showError(const QString& text);
	void showView(const QWidget* view, QMdiSubWindow* window) const;

	QMdiSubWindow* addView(const QString& title, QWidget* view,
	                       int width, int height, bool visible) const;
};

} // namespace qtmips64
