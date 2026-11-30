// QtMips64 - port portable a Qt6 de WinMIPS64.
#pragma once

#include <QDialog>

class QLineEdit;
class QSpinBox;

namespace qtmips64 {

class HexValueDialog : public QDialog
{
	Q_OBJECT
public:
	HexValueDialog(QWidget* parent, const QString& title,
	               const QString& name, const QString& value,
	               int maxDigits = 16);
	QString value() const;

private:
	QLineEdit* edit_;
};

class IntegerValueDialog : public QDialog
{
	Q_OBJECT
public:
	IntegerValueDialog(QWidget* parent, const QString& title,
	                   const QString& name, quint64 value);
	quint64 value() const;

protected:
	void accept() override;

private:
	QLineEdit* edit_;
	quint64 value_;
};

class DoubleValueDialog : public QDialog
{
	Q_OBJECT
public:
	DoubleValueDialog(QWidget* parent, const QString& title,
	                  const QString& name, const QString& value);
	QString value() const;

private:
	QLineEdit* edit_;
};

class ArchitectureDialog : public QDialog
{
	Q_OBJECT
public:
	ArchitectureDialog(QWidget* parent, int codeBits, int dataBits,
	                   int addLatency, int mulLatency, int divLatency);

	int codeBits() const;
	int dataBits() const;
	int addLatency() const;
	int mulLatency() const;
	int divLatency() const;

private:
	QSpinBox* codeBits_;
	QSpinBox* dataBits_;
	QSpinBox* addLatency_;
	QSpinBox* mulLatency_;
	QSpinBox* divLatency_;
};

} // namespace qtmips64
