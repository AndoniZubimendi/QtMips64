// QtMips64 - port portable a Qt6 de WinMIPS64.
#pragma once

#include "types.h"

#include <QScrollArea>
#include <QTableView>
#include <QTextBrowser>
#include <QWidget>

class QLabel;

namespace qtmips64 {

class Simulator;
class CodeCanvas;
class RegistersCanvas;
class DataCanvas;
class CyclesModel;
class InstructionsCanvas;
class IOCanvas;

class CodeView : public QScrollArea
{
	Q_OBJECT
public:
	explicit CodeView(Simulator* sim, QWidget* parent = nullptr);
	void refresh(bool followPc = false) const;
	void notifyChanged();

signals:
	void stateChanged();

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

signals:
	void stateChanged();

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

signals:
	void stateChanged();

private:
	Simulator* sim_;
	DataCanvas* canvas_;
};

class StatsView : public QTextBrowser
{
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
public:
	explicit CyclesView(Simulator* sim, QWidget* parent = nullptr);
	void refresh(bool follow = false) const;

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

private:
	Simulator* sim_;
	IOCanvas* canvas_;
	WORD32 lastNLines_;
};

} // namespace qtmips64
