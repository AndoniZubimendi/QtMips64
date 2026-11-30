// QtMips64 - port portable a Qt6 de WinMIPS64.
#pragma once

#include "types.h"
#include "step_outcome.h"
#include "syntax.h"

#include <QScrollArea>
#include <QPlainTextEdit>
#include <QTableView>
#include <QTextBrowser>
#include <QWidget>

class QLabel;
class QCheckBox;
class QPushButton;
class QTableView;
class QTimer;

namespace qtmips64 {

class Simulator;
class CodeCanvas;
class RegistersCanvas;
class DataCanvas;
class CyclesModel;
class InstructionsCanvas;
class IOCanvas;
class EventLogModel;

class EditorView : public QPlainTextEdit
{
	Q_OBJECT
public:
	explicit EditorView(Simulator* sim, QWidget* parent = nullptr);
	void loadFromFile(const QString& path);
	bool saveToFile(const QString& path);
	QString filePath() const { return filePath_; }
	void setFilePath(const QString& path) { filePath_ = path; }
	void highlightPipeline(const Simulator* sim);
	void centerOnAddress(WORD32 address);
	void highlightEvent(WORD32 address);
	void clearEventHighlight();
	void setErrorLine(int line) { errorLine_ = line; update(); }
	void clearErrorLine() { errorLine_ = 0; }
	int lineNumberAreaWidth() const;
	void updateLineNumberArea(const QRect& rect, int dy);
	void lineNumberAreaPaintEvent(QPaintEvent* event);
	bool isModified() const { return document()->isModified(); }

signals:
	void fileChanged(const QString& path);
	void stateChanged();
	void validationChanged(const QString& message);
	void addressSelected(WORD32 address);

protected:
	void mouseDoubleClickEvent(QMouseEvent* event) override;
	void resizeEvent(QResizeEvent* event) override;

private:
	QString filePath_;
	class LineNumberArea* lineNumberArea_ = nullptr;
	Simulator* sim_ = nullptr;
	int errorLine_ = 0;
	int eventLine_ = 0;
	QTimer* validationTimer_ = nullptr;
	std::vector<Diagnostic> diagnostics_;
	void runValidation();
};

class CodeView : public QScrollArea
{
	Q_OBJECT
public:
	explicit CodeView(Simulator* sim, QWidget* parent = nullptr);
	void refresh(bool followPc = false) const;
	void centerOnAddress(WORD32 address);
	void highlightEvent(WORD32 address);
	void clearEventHighlight();
	void notifyChanged();
	void notifyAddressSelected(WORD32 address);

signals:
	void stateChanged();
	void addressSelected(WORD32 address);

protected:
	void resizeEvent(QResizeEvent* event) override;

private:
	Simulator* sim_;
	CodeCanvas* canvas_;
};

class RegistersView : public QScrollArea
{
	Q_OBJECT
public:
	explicit RegistersView(Simulator* sim, QWidget* parent = nullptr);
	void refresh() const;
	void notifyChanged();
	void setHighlightedRegisters(std::vector<int> registers);
	void clearHighlightedRegisters();
	void notifyRegisterSelected(int reg);
	void notifyRegisterActivated(int reg);

signals:
	void stateChanged();
	void registerSelected(int reg);
	void registerActivated(int reg);

private:
	Simulator* sim_;
	RegistersCanvas* canvas_;
};

class DataView : public QScrollArea
{
	Q_OBJECT
public:
	explicit DataView(Simulator* sim, QWidget* parent = nullptr);
	void refresh() const;
	void notifyChanged();
	void highlightAddress(WORD32 address);
	void clearHighlight();
	void notifyAddressSelected(WORD32 address);

signals:
	void stateChanged();
	void addressSelected(WORD32 address);

private:
	Simulator* sim_;
	DataCanvas* canvas_;
};

class StatsView : public QTextBrowser
{
	Q_OBJECT
public:
	explicit StatsView(Simulator* sim, QWidget* parent = nullptr);
	void refresh();

private:
	Simulator* sim_;
};

class PipelineView : public QWidget
{
public:
	explicit PipelineView(Simulator* sim, QWidget* parent = nullptr);
	void refresh();

protected:
	void paintEvent(QPaintEvent* event) override;

private:
	Simulator* sim_;
};

class CyclesView : public QTableView
{
	Q_OBJECT
public:
	explicit CyclesView(Simulator* sim, QWidget* parent = nullptr);
	void refresh(bool follow = false) const;
	void highlightEvent(unsigned cycle, WORD32 address);
	void clearHighlight();
	unsigned cycleForColumn(int column) const;

signals:
	void cycleSelected(unsigned cycle);

protected:
	void resizeEvent(QResizeEvent* event) override;
	void showEvent(QShowEvent* event) override;

private:
	void updateCorner() const;

	Simulator* sim_;
	CyclesModel* model_;
	QLabel* cornerLabel_;
};

class InstructionsView : public QScrollArea
{
public:
	explicit InstructionsView(Simulator* sim, QWidget* parent = nullptr);
	void refresh(bool follow = false) const;

private:
	Simulator* sim_;
	InstructionsCanvas* canvas_;
};

class IOView : public QScrollArea
{
	Q_OBJECT
public:
	explicit IOView(Simulator* sim, QWidget* parent = nullptr);
	void refresh();
	void focusInput() const;
	void notifyInputReady();
	void notifyInputChanged();

signals:
	void inputReady();
	void inputChanged();

protected:
	void resizeEvent(QResizeEvent* event) override;

private:
	Simulator* sim_;
	IOCanvas* canvas_;
	WORD32 lastNLines_;
};

class EventLogView : public QWidget
{
	Q_OBJECT
public:
	explicit EventLogView(Simulator* sim, QWidget* parent = nullptr);
	void refresh();

signals:
	void eventActivated(unsigned cycle, WORD32 address);

private:
	Simulator* sim_;
	QTableView* table_;
	EventLogModel* model_;
	QCheckBox* hazardsFilter_;
	QCheckBox* branchesFilter_;
	QCheckBox* structuralFilter_;
	QCheckBox* errorsFilter_;
	QPushButton* clearButton_;
	bool filtersEnabled(SimulationEventKind kind) const;
};

} // namespace qtmips64
