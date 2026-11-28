// QtMips64 - port portable a Qt6 de WinMIPS64.
#include "dialogs.h"
#include "ui_utils.h"

#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QSpinBox>
#include <QVBoxLayout>

namespace qtmips64 {

HexValueDialog::HexValueDialog(QWidget* parent, const QString& title,
                               const QString& name, const QString& value,
                               const int maxDigits)
	: QDialog(parent),
	  edit_(new QLineEdit(this))
{
	setWindowTitle(title);
	setModal(true);

	auto* form = new QFormLayout;
	form->addRow(name, edit_);

	edit_->setText(value);
	edit_->setFont(monospaceFont(11));
	edit_->selectAll();
	edit_->setValidator(new QRegularExpressionValidator(
		QRegularExpression(QString("^[0-9A-Fa-f]{1,%1}$").arg(maxDigits)), edit_));

	auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
	connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
	connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

	auto* layout = new QVBoxLayout(this);
	layout->addLayout(form);
	layout->addWidget(buttons);
}

QString HexValueDialog::value() const
{
	return edit_->text();
}

IntegerValueDialog::IntegerValueDialog(QWidget* parent, const QString& title,
                                       const QString& name, const quint64 value)
	: QDialog(parent),
	  edit_(new QLineEdit(this)),
	  value_(value)
{
	setWindowTitle(title);
	setModal(true);

	auto* form = new QFormLayout;
	form->addRow(name, edit_);

	edit_->setText("0x" + QString::number(value, 16).rightJustified(16, QLatin1Char('0')));
	edit_->setFont(monospaceFont(11));
	edit_->selectAll();

	auto* hint = new QLabel(
		"Decimal (puede ser negativo) o hexadecimal con prefijo 0x.", this);
	hint->setWordWrap(true);
	hint->setStyleSheet("color: palette(mid);");

	auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
	connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
	connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

	auto* layout = new QVBoxLayout(this);
	layout->addLayout(form);
	layout->addWidget(hint);
	layout->addWidget(buttons);
}

quint64 IntegerValueDialog::value() const
{
	return value_;
}

void IntegerValueDialog::accept()
{
	const QString text = edit_->text().trimmed();
	QString number = text;
	bool negative = false;

	if (number.startsWith(QLatin1Char('+')))
		number.remove(0, 1);
	else if (number.startsWith(QLatin1Char('-')))
	{
		negative = true;
		number.remove(0, 1);
	}

	bool ok = false;
	quint64 parsed = 0;

	if (number.startsWith("0x", Qt::CaseInsensitive))
	{
		if (negative || number.size() <= 2)
		{
			ok = false;
		}
		else
		{
			parsed = number.mid(2).toULongLong(&ok, 16);
		}
	}
	else if (negative)
	{
		const qint64 signedValue = text.toLongLong(&ok, 10);
		if (ok)
			parsed = static_cast<quint64>(signedValue);
	}
	else
	{
		parsed = number.toULongLong(&ok, 10);
	}

	if (!ok)
	{
		QMessageBox::warning(
			this, "Valor inválido",
			"Ingrese un número decimal (puede ser negativo) o un hexadecimal "
			"con prefijo 0x que entre en 64 bits.");
		edit_->selectAll();
		edit_->setFocus();
		return;
	}

	value_ = parsed;
	QDialog::accept();
}

DoubleValueDialog::DoubleValueDialog(QWidget* parent, const QString& title,
                                     const QString& name, const QString& value)
	: QDialog(parent),
	  edit_(new QLineEdit(this))
{
	setWindowTitle(title);
	setModal(true);

	auto* form = new QFormLayout;
	form->addRow(name, edit_);

	edit_->setText(value);
	edit_->setFont(monospaceFont(11));
	edit_->selectAll();
	edit_->setValidator(new QRegularExpressionValidator(
		QRegularExpression("^-?(?:[0-9]+(?:\\.[0-9]*)?|\\.[0-9]+)(?:[eE][+-]?[0-9]+)?$"),
		edit_));

	auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
	connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
	connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

	auto* layout = new QVBoxLayout(this);
	layout->addLayout(form);
	layout->addWidget(buttons);
}

QString DoubleValueDialog::value() const
{
	return edit_->text();
}

ArchitectureDialog::ArchitectureDialog(QWidget* parent, const int codeBits, const int dataBits,
                                       const int addLatency, const int mulLatency, const int divLatency)
	: QDialog(parent)
{
	setWindowTitle("Configurar Arquitectura");
	setModal(true);

	codeBits_ = new QSpinBox(this);
	codeBits_->setRange(8, 13);
	codeBits_->setValue(codeBits);

	dataBits_ = new QSpinBox(this);
	dataBits_->setRange(4, 11);
	dataBits_->setValue(dataBits);

	addLatency_ = new QSpinBox(this);
	addLatency_->setRange(2, 8);
	addLatency_->setValue(addLatency);

	mulLatency_ = new QSpinBox(this);
	mulLatency_->setRange(2, 8);
	mulLatency_->setValue(mulLatency);

	divLatency_ = new QSpinBox(this);
	divLatency_->setRange(10, 30);
	divLatency_->setValue(divLatency);

	auto* form = new QFormLayout;
	form->addRow("Bus de Direcciones de Código", codeBits_);
	form->addRow("Bus de Direcciones de Datos", dataBits_);
	form->addRow("Latencia del Sumador PF", addLatency_);
	form->addRow("Latencia del Multiplicador", mulLatency_);
	form->addRow("Latencia del Divisor", divLatency_);

	auto* warning = new QLabel("Advertencia: Esto causará un Reset!", this);
	warning->setStyleSheet("color: #a00000;");

	auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
	connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
	connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

	auto* layout = new QVBoxLayout(this);
	layout->addLayout(form);
	layout->addWidget(warning);
	layout->addWidget(buttons);
}

int ArchitectureDialog::codeBits() const { return codeBits_->value(); }
int ArchitectureDialog::dataBits() const { return dataBits_->value(); }
int ArchitectureDialog::addLatency() const { return addLatency_->value(); }
int ArchitectureDialog::mulLatency() const { return mulLatency_->value(); }
int ArchitectureDialog::divLatency() const { return divLatency_->value(); }

} // namespace qtmips64
