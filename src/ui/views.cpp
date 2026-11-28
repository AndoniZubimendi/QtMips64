// QtMips64 - port portable a Qt6 de WinMIPS64.
#include "views.h"

#include "dialogs.h"
#include "history.h"
#include "simulator.h"
#include "ui_utils.h"

#include <QFontMetrics>
#include <QKeyEvent>
#include <QAbstractTableModel>
#include <QHeaderView>
#include <QLabel>
#include <QStyledItemDelegate>
#include <QMouseEvent>
#include <QPainter>
#include <QScrollBar>
#include <QTransform>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <QStringList>

namespace qtmips64 {

namespace {

QString word64ToHex(WORD64 value)
{
	char buffer[32];
	snprintf(buffer, sizeof(buffer), "%016llx",
	         static_cast<unsigned long long>(value));
	return QString::fromLatin1(buffer);
}

QString word32ToHex(WORD32 value)
{
	char buffer[16];
	snprintf(buffer, sizeof(buffer), "%08x", static_cast<unsigned>(value));
	return QString::fromLatin1(buffer);
}

QString doubleToText(double value)
{
	char buffer[64];
	snprintf(buffer, sizeof(buffer), "%016.8lf", value);
	return QString::fromLatin1(buffer);
}

QString addressToHex(WORD32 address, unsigned memorySize)
{
	int addressBits = bits(static_cast<int>(memorySize));
	int bytes = (addressBits + 7) / 8;
	if (bytes <= 0) bytes = 1;
	QString text = QString::number(address, 16);
	return text.rightJustified(bytes * 2, QLatin1Char('0'));
}

QColor sourceColor(SIGNED32 source, bool fp)
{
	if (source == FROM_ID) return mipsColor(MIPS_CYAN);
	if (source == FROM_EX) return mipsColor(MIPS_RED);
	if (source == FROM_MEM) return mipsColor(MIPS_GREEN);
	if (fp)
	{
		if (source == FROM_ADD) return mipsColor(MIPS_DGREEN);
		if (source == FROM_MUL) return mipsColor(MIPS_DCYAN);
		if (source == FROM_DIV) return mipsColor(MIPS_DYELLOW);
	}
	if (source <= NOT_AVAILABLE) return mipsColor(MIPS_GREY);
	return Qt::black;
}

QString mnemonicAt(Simulator* sim, WORD32 address)
{
	unsigned index = address / 4;
	if (index < sim->mnemonic.size())
		return fromUtf8(sim->mnemonic[index]);
	return QString();
}

} // namespace

// ===========================================================================
// Code view
// ===========================================================================

class CodeCanvas : public QWidget
{
public:
	CodeCanvas(Simulator* sim, CodeView* view)
		: QWidget(nullptr), sim_(sim), view_(view)
	{
		setAttribute(Qt::WA_OpaquePaintEvent);
		setFocusPolicy(Qt::NoFocus);
	}

	int lineHeight() const
	{
		return QFontMetrics(monospaceFont(10)).height() + 2;
	}

	void refreshCanvas(bool followPc)
	{
		const int total = static_cast<int>(sim_->CODESIZE / 4);
		const int lh = lineHeight();
		const int width = qMax(1000, view_->viewport()->width() - 2);
		const int height = qMax(1, total * lh);
		if (size() != QSize(width, height))
			setFixedSize(width, height);

		if (followPc)
		{
			const int pcLine = static_cast<int>(sim_->cpu.PC / 4);
			const int top = pcLine * lh;
			const int viewHeight = view_->viewport()->height();
			const int current = view_->verticalScrollBar()->value();
			if (top < current || top + lh > current + viewHeight)
				view_->verticalScrollBar()->setValue(
					qMax(0, top - viewHeight + 2 * lh));
		}
		update();
	}

protected:
	void paintEvent(QPaintEvent* event) override
	{
		QPainter p(this);
		p.fillRect(event->rect(), Qt::white);

		QFont font = monospaceFont(10);
		p.setFont(font);
		QFontMetrics fm(font);
		const int lh = lineHeight();
		const int first = qMax(0, event->rect().top() / lh);
		const int last = qMin(static_cast<int>(sim_->CODESIZE / 4) - 1,
		                      event->rect().bottom() / lh + 1);

		for (int line = first; line <= last; ++line)
		{
			WORD32 address = static_cast<WORD32>(line * 4);
			QColor background = Qt::white;

			if (address == sim_->cpu.PC) background = mipsColor(MIPS_YELLOW);
			if (sim_->pipe.if_id.active && address == sim_->pipe.if_id.IR)
				background = mipsColor(MIPS_CYAN);
			if (sim_->pipe.integer.active && address == sim_->pipe.integer.IR)
				background = mipsColor(MIPS_RED);
			if (sim_->pipe.ex_mem.active && address == sim_->pipe.ex_mem.IR)
				background = mipsColor(MIPS_GREEN);
			if (sim_->pipe.mem_wb.active && address == sim_->pipe.mem_wb.IR)
				background = mipsColor(MIPS_MAGENTA);
			for (int j = 0; j < static_cast<int>(sim_->ADD_LATENCY) && j < 10; ++j)
				if (sim_->pipe.a[j].active && address == sim_->pipe.a[j].IR)
					background = mipsColor(MIPS_DGREEN);
			for (int j = 0; j < static_cast<int>(sim_->MUL_LATENCY) && j < 10; ++j)
				if (sim_->pipe.m[j].active && address == sim_->pipe.m[j].IR)
					background = mipsColor(MIPS_DCYAN);
			if (sim_->pipe.div.active && address == sim_->pipe.div.IR)
				background = mipsColor(MIPS_DYELLOW);

			const int top = line * lh;
			p.fillRect(0, top, width(), lh, background);

			QColor textColor = Qt::black;
			if (sim_->cpu.cstat[address] & 1) textColor = mipsColor(MIPS_BLUE);
			else if (sim_->cpu.cstat[address] & 4) textColor = mipsColor(MIPS_RED);
			p.setPen(textColor);

			QString source = line < static_cast<int>(sim_->codelines.size())
				? fromUtf8(sim_->codelines[static_cast<size_t>(line)])
				: QString();
			QString marker = (sim_->cpu.cstat[address] & 2) ? QString(QChar(0x00AB)) : " ";
			QString text = addressToHex(address, sim_->CODESIZE) + marker +
				word32ToHex(pack32(&sim_->cpu.code[address])) + " " + source;
			p.drawText(4, top + fm.ascent() + 1, text);
		}
	}

	void mouseDoubleClickEvent(QMouseEvent* event) override
	{
		if (event->button() != Qt::LeftButton) return;
		const int line = event->position().toPoint().y() / lineHeight();
		WORD32 address = static_cast<WORD32>(line * 4);
		if (address >= sim_->CODESIZE) return;
		sim_->toggleBreakpoint(address);
		view_->notifyChanged();
		update();
	}

private:
	Simulator* sim_;
	CodeView* view_;
};

CodeView::CodeView(Simulator* sim, QWidget* parent)
	: QScrollArea(parent),
	  sim_(sim),
	  canvas_(new CodeCanvas(sim, this))
{
	setWidgetResizable(false);
	setFrameShape(QFrame::NoFrame);
	setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
	setFocusPolicy(Qt::StrongFocus);
	setMinimumSize(240, 160);
	setWidget(canvas_);
}

void CodeView::resizeEvent(QResizeEvent* event)
{
	QScrollArea::resizeEvent(event);
	refresh(false);
}

void CodeView::refresh(bool followPc)
{
	canvas_->refreshCanvas(followPc);
}

void CodeView::notifyChanged()
{
	emit stateChanged();
}

// ===========================================================================
// Registers view
// ===========================================================================

class RegistersCanvas : public QWidget
{
public:
	RegistersCanvas(Simulator* sim, RegistersView* view)
		: QWidget(nullptr), sim_(sim), view_(view)
	{
		setAttribute(Qt::WA_OpaquePaintEvent);
		setMouseTracking(true);
	}

	int lineHeight() const
	{
		return QFontMetrics(monospaceFont(10)).height() + 2;
	}

	void refreshCanvas()
	{
		const int lh = lineHeight();
		setFixedSize(600, 32 * lh + 6);
		if (hoverRow_ >= 0)
			setToolTip(tooltipFor(hoverRow_));
		update();
	}

protected:
	void paintEvent(QPaintEvent* event) override
	{
		QPainter p(this);
		p.fillRect(event->rect(), Qt::white);
		p.setFont(monospaceFont(10));
		QFontMetrics fm(p.font());
		const int lh = lineHeight();
		const int baseline = fm.ascent() + 1;

		for (int i = 0; i < 32; ++i)
		{
			const int y = i * lh;
			if (y + lh < event->rect().top() || y > event->rect().bottom())
				continue;

			char name[32];
			registerName(i, name, sim_->registers_as_numbers);
			QString displayName = QString::fromLatin1(name).trimmed();

			p.setPen(sourceColor(sim_->cpu.rreg[i].source, false));
			p.drawText(IntNameX, y + baseline, displayName);
			p.drawText(IntValueX, y + baseline,
			           word64ToHex(sim_->cpu.rreg[i].val));

			DOUBLE64 number;
			number.s = static_cast<SIGNED64>(sim_->cpu.rreg[i + 32].val);
			p.setPen(sourceColor(sim_->cpu.rreg[i + 32].source, true));
			p.drawText(FpNameX, y + baseline, QString("F%1=").arg(i));
			p.drawText(FpValueX, y + baseline, doubleToText(number.d));
		}
	}

	void mouseDoubleClickEvent(QMouseEvent* event) override
	{
		if (event->button() != Qt::LeftButton) return;
		const int row = event->position().toPoint().y() / lineHeight();
		if (row < 0 || row >= 32) return;

		const bool fp = event->position().toPoint().x() >= FpColumnX;
		const int index = fp ? row + 32 : row;

		if (sim_->cpu.rreg[index].source != FROM_REGISTER) return;
		if (!fp && row == 0) return;

		if (fp)
		{
			DOUBLE64 number;
			number.s = static_cast<SIGNED64>(sim_->cpu.rreg[index].val);
			DoubleValueDialog dialog(this, "Registro de Punto Flotante",
			                         QString("F%1=").arg(row),
			                         doubleToText(number.d));
			if (dialog.exec() != QDialog::Accepted) return;
			number.d = atof(dialog.value().toLatin1().constData());
			sim_->cpu.rreg[index].val = number.u;
			sim_->cpu.wreg[index].val = number.u;
		}
		else
		{
			IntegerValueDialog dialog(this, "Registro",
			                          nameFor(row),
			                          sim_->cpu.rreg[index].val);
			if (dialog.exec() != QDialog::Accepted) return;
			const WORD64 value = static_cast<WORD64>(dialog.value());
			sim_->cpu.rreg[index].val = value;
			sim_->cpu.wreg[index].val = value;
		}

		view_->notifyChanged();
		update();
	}

	void mouseMoveEvent(QMouseEvent* event) override
	{
		const QPoint pos = event->position().toPoint();
		const int row = pos.y() / lineHeight();
		const bool overInteger = row >= 0 && row < 32 && pos.x() < FpColumnX;

		if (!overInteger)
		{
			if (hoverRow_ != -1)
			{
				hoverRow_ = -1;
				setToolTip(QString());
			}
		}
		else if (row != hoverRow_)
		{
			hoverRow_ = row;
			setToolTip(tooltipFor(row));
		}

		QWidget::mouseMoveEvent(event);
	}

	void leaveEvent(QEvent* event) override
	{
		hoverRow_ = -1;
		setToolTip(QString());
		QWidget::leaveEvent(event);
	}

private:
	static constexpr int IntNameX = 4;
	static constexpr int IntValueX = 72;
	static constexpr int FpNameX = 350;
	static constexpr int FpValueX = 420;
	static constexpr int FpColumnX = 340;

	QString conventionNameFor(int reg) const
	{
		char buffer[32];
		registerName(reg, buffer, FALSE);
		QString name = QString::fromLatin1(buffer).trimmed();
		if (name.endsWith(QLatin1Char('=')))
		{
			name.chop(1);
			name = name.trimmed();
		}
		return name;
	}

	QString tooltipFor(int reg) const
	{
		const QString formal = QString("R%1").arg(reg);
		const QString conventional = conventionNameFor(reg);
		const QString primary = sim_->registers_as_numbers ? formal : conventional;
		const QString secondary = sim_->registers_as_numbers ? conventional : formal;
		const qint64 value = static_cast<qint64>(sim_->cpu.rreg[reg].val);

		return QString("%1 (%2)\nDecimal: %3\nHex: 0x%4")
			.arg(primary, secondary)
			.arg(value)
			.arg(word64ToHex(sim_->cpu.rreg[reg].val));
	}

	QString nameFor(int reg) const
	{
		char buffer[32];
		registerName(reg, buffer, sim_->registers_as_numbers);
		return QString::fromLatin1(buffer).trimmed();
	}

	Simulator* sim_;
	RegistersView* view_;
	int hoverRow_ = -1;
};

RegistersView::RegistersView(Simulator* sim, QWidget* parent)
	: QScrollArea(parent),
	  sim_(sim),
	  canvas_(new RegistersCanvas(sim, this))
{
	setWidgetResizable(false);
	setFrameShape(QFrame::NoFrame);
	setFocusPolicy(Qt::StrongFocus);
	setMinimumSize(240, 160);
	setWidget(canvas_);
}

void RegistersView::refresh()
{
	canvas_->refreshCanvas();
}

void RegistersView::notifyChanged()
{
	emit stateChanged();
}

// ===========================================================================
// Data view
// ===========================================================================

class DataCanvas : public QWidget
{
public:
	DataCanvas(Simulator* sim, DataView* view)
		: QWidget(nullptr), sim_(sim), view_(view)
	{
		setAttribute(Qt::WA_OpaquePaintEvent);
	}

	int lineHeight() const
	{
		return QFontMetrics(monospaceFont(10)).height() + 2;
	}

	void refreshCanvas()
	{
		const int rows = static_cast<int>(sim_->DATASIZE / STEP);
		setFixedSize(900, qMax(1, rows * lineHeight() + 6));
		update();
	}

protected:
	void paintEvent(QPaintEvent* event) override
	{
		QPainter p(this);
		p.fillRect(event->rect(), Qt::white);
		p.setFont(monospaceFont(10));
		QFontMetrics fm(p.font());
		const int lh = lineHeight();
		const int first = qMax(0, event->rect().top() / lh);
		const int rows = static_cast<int>(sim_->DATASIZE / STEP);
		const int last = qMin(rows - 1, event->rect().bottom() / lh + 1);

		for (int row = first; row <= last; ++row)
		{
			unsigned address = static_cast<unsigned>(row * STEP);
			WORD64 value = pack(&sim_->cpu.data[address]);
			QString source = row < static_cast<int>(sim_->datalines.size())
				? fromUtf8(sim_->datalines[static_cast<size_t>(row)])
				: QString();
			QString text = addressToHex(address, sim_->DATASIZE) + "  " +
				word64ToHex(value) + " " + source;
			p.setPen(Qt::black);
			p.drawText(4, row * lh + fm.ascent() + 1, text);
		}
	}

	void mouseDoubleClickEvent(QMouseEvent* event) override
	{
		const int row = event->position().toPoint().y() / lineHeight();
		if (row < 0) return;
		unsigned address = static_cast<unsigned>(row * STEP);
		if (address >= sim_->DATASIZE) return;

		if (event->button() == Qt::LeftButton)
		{
			HexValueDialog dialog(this, "Cambiar Memoria de Datos",
			                      "Dirección:", word64ToHex(pack(&sim_->cpu.data[address])),
			                      16);
			if (dialog.exec() != QDialog::Accepted) return;
			WORD64 value = strtoint64(
				const_cast<char*>(dialog.value().toLatin1().constData()),
				nullptr, 16);
			unpack(value, &sim_->cpu.data[address]);
			std::fill(sim_->cpu.dstat.data() + address,
			          sim_->cpu.dstat.data() + address + STEP, WRITTEN);
		}
		else if (event->button() == Qt::RightButton)
		{
			DOUBLE64 number;
			number.u = pack(&sim_->cpu.data[address]);
			QString current = doubleToText(number.d);
			double test = atof(current.toLatin1().constData());
			if (number.u != 0 && test == 0.0) return;

			DoubleValueDialog dialog(this, "Cambiar Memoria de Datos (FP)",
			                         "Dirección:", current);
			if (dialog.exec() != QDialog::Accepted) return;
			number.d = atof(dialog.value().toLatin1().constData());
			unpack(number.u, &sim_->cpu.data[address]);
			std::fill(sim_->cpu.dstat.data() + address,
			          sim_->cpu.dstat.data() + address + STEP, WRITTEN);
		}
		else
		{
			return;
		}

		view_->notifyChanged();
		update();
	}

private:
	Simulator* sim_;
	DataView* view_;
};

DataView::DataView(Simulator* sim, QWidget* parent)
	: QScrollArea(parent),
	  sim_(sim),
	  canvas_(new DataCanvas(sim, this))
{
	setWidgetResizable(false);
	setFrameShape(QFrame::NoFrame);
	setFocusPolicy(Qt::StrongFocus);
	setMinimumSize(240, 160);
	setWidget(canvas_);
}

void DataView::refresh()
{
	canvas_->refreshCanvas();
}

void DataView::notifyChanged()
{
	emit stateChanged();
}

// ===========================================================================
// Statistics view
// ===========================================================================

StatsView::StatsView(Simulator* sim, QWidget* parent)
	: QTextBrowser(parent), sim_(sim)
{
	setReadOnly(true);
	setFrameShape(QFrame::NoFrame);
	setFont(monospaceFont(10));
	setStyleSheet("QTextBrowser { background: white; color: black; }");
	setMinimumSize(220, 160);
	refresh();
}

void StatsView::refresh()
{
	QString html;
	html += "<pre style=\"font-family:'DejaVu Sans Mono','Courier New',monospace; margin:4px;\">";
	html += "<span style=\"color:#c00000;font-weight:bold;\"> Ejecución</span>\n";
	html += QString(" %1 %2\n")
		.arg(sim_->cycles)
		.arg(sim_->cycles == 1 ? "Ciclo" : "Ciclos");
	html += QString(" %1 %2\n")
		.arg(sim_->instructions)
		.arg(sim_->instructions == 1 ? "Instrucción" : "Instrucciones");
	if (sim_->instructions > 0)
	{
		html += QString(" %1 Ciclos Por Instrucción (CPI)\n")
			.arg(QString::number(static_cast<double>(sim_->cycles) /
			                     sim_->instructions, 'f', 3));
	}

	html += "<span style=\"color:#c00000;font-weight:bold;\"> Atascos</span>\n";
	html += QString(" %1 %2\n").arg(sim_->raw_stalls)
		.arg(sim_->raw_stalls == 1 ? "Atasco RAW" : "Atascos RAW");
	html += QString(" %1 %2\n").arg(sim_->waw_stalls)
		.arg(sim_->waw_stalls == 1 ? "Atasco WAW" : "Atascos WAW");
	html += QString(" %1 %2\n").arg(sim_->war_stalls)
		.arg(sim_->war_stalls == 1 ? "Atasco WAR" : "Atascos WAR");
	html += QString(" %1 %2\n").arg(sim_->structural_stalls)
		.arg(sim_->structural_stalls == 1 ? "Atasco Estructural" : "Atascos Estructurales");
	html += QString(" %1 %2\n").arg(sim_->branch_taken_stalls)
		.arg(sim_->branch_taken_stalls == 1 ? "Atasco Branch Taken" : "Atascos Branch Taken");
	html += QString(" %1 %2\n").arg(sim_->branch_misprediction_stalls)
		.arg(sim_->branch_misprediction_stalls == 1 ? "Atasco Branch Misprediction" : "Atascos Branch Misprediction");

	html += "<span style=\"color:#c00000;font-weight:bold;\"> Tamaño del Código</span>\n";
	html += QString(" %1 Bytes\n").arg(sim_->codeptr);
	html += "</pre>";

	setHtml(html);
}

// ===========================================================================
// Pipeline view
// ===========================================================================

PipelineView::PipelineView(Simulator* sim, QWidget* parent)
	: QWidget(parent), sim_(sim)
{
	setMinimumSize(280, 220);
	setAutoFillBackground(true);
}

void PipelineView::refresh()
{
	update();
}

void PipelineView::paintEvent(QPaintEvent*)
{
	QPainter p(this);
	p.setRenderHint(QPainter::Antialiasing, true);
	p.fillRect(rect(), Qt::white);

	// El diagrama original es más alto que ancho y la ventana del port suele
	// ser ancha y baja.  Se permite un estiramiento horizontal acotado para
	// aprovechar el ancho sin deformar demasiado las unidades.
	constexpr double MaxHorizontalStretch = 2.6;
	const double sx = width() / 1100.0 * 0.94;
	const double sy = height() / 1600.0 * 0.94;
	const double scaleY = std::min(sx, sy);
	const double scaleX = std::min(sx, scaleY * MaxHorizontalStretch);

	QTransform layout;
	layout.translate(width() / 2.0, height() / 2.0);
	layout.scale(scaleX, scaleY);

	p.save();
	p.setTransform(layout);

	QFont labelFont = uiFont();
	labelFont.setPixelSize(48);
	QFont mnemonicFont = uiFont();
	mnemonicFont.setPixelSize(28);

	// Las formas se estiran horizontalmente para aprovechar la ventana, pero
	// el texto se dibuja en coordenadas de dispositivo para que no se deforme.
	auto drawLabel = [&](const QPointF& pos, const QString& text,
	                     const QFont& baseFont, const QColor& color) {
		p.save();
		p.resetTransform();
		p.setPen(color);
		QFont font = baseFont;
		font.setPixelSize(qMax(6, qRound(baseFont.pixelSize() * scaleY)));
		p.setFont(font);
		p.drawText(layout.map(pos), text);
		p.restore();
	};

	auto stage = [&](const QRectF& rectBox, const QString& title,
	                 const QPointF& titlePos, bool active,
	                 const QColor& activeColor, const QString& mnemonic,
	                 const QPointF& mnemonicPos) {
		p.setPen(Qt::black);
		p.setBrush(active ? activeColor : QColor(Qt::white));
		p.drawRect(rectBox);
		drawLabel(titlePos, title, labelFont, Qt::black);
		if (active && !mnemonic.isEmpty())
			drawLabel(mnemonicPos, mnemonic, mnemonicFont, mipsColor(MIPS_BLUE));
	};

	stage(QRectF(-450, -150, 100, 300), "IF", QPointF(-415, 100),
	      true, mipsColor(MIPS_YELLOW), mnemonicAt(sim_, sim_->cpu.PC),
	      QPointF(-440, 0));
	stage(QRectF(-300, -150, 100, 300), "ID", QPointF(-270, 100),
	      sim_->pipe.if_id.active, mipsColor(MIPS_CYAN),
	      mnemonicAt(sim_, sim_->pipe.if_id.IR), QPointF(-290, 0));
	stage(QRectF(-50, 400, 100, 300), "EX", QPointF(-20, 640),
	      sim_->pipe.integer.active, mipsColor(MIPS_RED),
	      mnemonicAt(sim_, sim_->pipe.integer.IR), QPointF(-40, 520));
	stage(QRectF(200, -150, 100, 300), "MEM", QPointF(220, 100),
	      sim_->pipe.ex_mem.active, mipsColor(MIPS_GREEN),
	      mnemonicAt(sim_, sim_->pipe.ex_mem.IR), QPointF(210, 0));
	stage(QRectF(350, -150, 100, 300), "WB", QPointF(375, 100),
	      sim_->pipe.mem_wb.active, mipsColor(MIPS_MAGENTA),
	      mnemonicAt(sim_, sim_->pipe.mem_wb.IR), QPointF(360, 0));

	p.setPen(Qt::black);
	p.drawLine(QPointF(-350, 0), QPointF(-300, 0));
	p.drawLine(QPointF(-200, 100), QPointF(-50, 550));
	p.drawLine(QPointF(50, 550), QPointF(200, 100));
	p.drawLine(QPointF(300, 0), QPointF(350, 0));

	double unit = 100.0 / std::max(1, static_cast<int>(sim_->MUL_LATENCY));
	double shift = unit / 2.0;
	p.drawLine(QPointF(-200, 65), QPointF(-150 + shift, 100));
	for (int i = 0; i < static_cast<int>(sim_->MUL_LATENCY) && i < 10; ++i)
	{
		QRectF box(-150 + 3.0 * i * unit + shift, 0, 2.0 * unit, 200);
		p.setBrush(sim_->pipe.m[i].active ? mipsColor(MIPS_DCYAN) : QColor(Qt::white));
		p.drawRect(box);
		if (i < static_cast<int>(sim_->MUL_LATENCY) - 1)
			p.drawLine(QPointF(-150 + (2 + 3.0 * i) * unit + shift, 100),
			           QPointF(-150 + (3 + 3.0 * i) * unit + shift, 100));
	}
	p.drawLine(QPointF(-150 + (2 + 3.0 * (sim_->MUL_LATENCY - 1)) * unit + shift, 100),
	           QPointF(200, 65));

	unit = 100.0 / std::max(1, static_cast<int>(sim_->ADD_LATENCY));
	shift = unit / 2.0;
	p.drawLine(QPointF(-200, -65), QPointF(-150 + shift, -150));
	for (int i = 0; i < static_cast<int>(sim_->ADD_LATENCY) && i < 10; ++i)
	{
		QRectF box(-150 + 3.0 * i * unit + shift, -250, 2.0 * unit, 200);
		p.setBrush(sim_->pipe.a[i].active ? mipsColor(MIPS_DGREEN) : QColor(Qt::white));
		p.drawRect(box);
		if (i < static_cast<int>(sim_->ADD_LATENCY) - 1)
			p.drawLine(QPointF(-150 + (2 + 3.0 * i) * unit + shift, -150),
			           QPointF(-150 + (3 + 3.0 * i) * unit + shift, -150));
	}
	p.drawLine(QPointF(-150 + (2 + 3.0 * (sim_->ADD_LATENCY - 1)) * unit + shift, -150),
	           QPointF(200, -65));

	p.drawLine(QPointF(-200, -100), QPointF(-100, -550));
	p.setBrush(sim_->pipe.div.active ? mipsColor(MIPS_DYELLOW) : QColor(Qt::white));
	p.drawRect(QRectF(-100, -700, 200, 300));
	p.drawLine(QPointF(100, -550), QPointF(200, -100));

	drawLabel(QPointF(-50, 300), "Multiplier", labelFont, Qt::black);
	drawLabel(QPointF(-75, -280), "FP Adder", labelFont, Qt::black);
	drawLabel(QPointF(-60, -500),
	          QString("  DIV  %1").arg(sim_->pipe.div.cycles),
	          labelFont, Qt::black);

	p.restore();
}

// ===========================================================================
// Cycles view
// ===========================================================================

namespace {

constexpr int CycleRowHeight = 14;
constexpr int CycleColumnWidth = 32;

QColor cycleStageColor(int stage)
{
	switch (stage)
	{
	case IFETCH: return mipsColor(MIPS_YELLOW);
	case IDECODE: return mipsColor(MIPS_CYAN);
	case INTEX: return mipsColor(MIPS_RED);
	case MULEX: return mipsColor(MIPS_DCYAN);
	case ADDEX: return mipsColor(MIPS_DGREEN);
	case DIVEX: return mipsColor(MIPS_DYELLOW);
	case MEMORY: return mipsColor(MIPS_GREEN);
	case WRITEB: return mipsColor(MIPS_MAGENTA);
	default: return QColor();
	}
}

} // namespace

class CyclesModel : public QAbstractTableModel
{
public:
	enum Roles
	{
		StageRole = Qt::UserRole + 1,
		LabelRole
	};

	explicit CyclesModel(Simulator* sim, QObject* parent = nullptr)
		: QAbstractTableModel(parent), sim_(sim)
	{
		veryStart_ = sim_->history[0].start_cycle;
	}

	void refresh()
	{
		beginResetModel();
		veryStart_ = sim_->history[0].start_cycle;
		endResetModel();
	}

	int rowCount(const QModelIndex&) const override
	{
		return static_cast<int>(sim_->entries);
	}

	int columnCount(const QModelIndex&) const override
	{
		const unsigned width = sim_->cycles >= veryStart_
			? sim_->cycles - veryStart_ + 2 : 2;
		return static_cast<int>(width);
	}

	QVariant data(const QModelIndex& index, int role) const override
	{
		if (!index.isValid()) return QVariant();
		const int row = index.row();
		if (row < 0 || row >= static_cast<int>(sim_->entries))
			return QVariant();

		const record& history = sim_->history[row];
		if (sim_->cycles < history.start_cycle)
			return QVariant();

		const int offset = static_cast<int>(history.start_cycle) -
		                   static_cast<int>(veryStart_);
		const int j = index.column() - offset;
		const int maxJ = static_cast<int>(sim_->cycles - history.start_cycle);
		if (j < 0 || j > maxJ || j >= 500)
			return QVariant();

		const entry& cell = history.status[j];
		if (cell.stage == 0)
			return QVariant();

		if (role == StageRole)
			return static_cast<int>(cell.stage);
		if (role == LabelRole || role == Qt::DisplayRole)
			return fromUtf8(cycleCellLabel(history, j));
		if (role == Qt::BackgroundRole)
			return cycleStageColor(cell.stage);
		return QVariant();
	}

	QVariant headerData(int section, Qt::Orientation orientation, int role) const override
	{
		if (orientation == Qt::Horizontal)
		{
			if (role == Qt::DisplayRole)
				return QString::number(veryStart_ + static_cast<unsigned>(section));
			if (role == Qt::TextAlignmentRole)
				return static_cast<int>(Qt::AlignCenter);
			if (role == Qt::FontRole)
				return monospaceFont(8);
			return QVariant();
		}

		if (role == Qt::DisplayRole)
		{
			if (section < 0 || section >= static_cast<int>(sim_->entries))
				return QString();
			const unsigned index = sim_->history[section].IR / 4;
			if (index < sim_->assembly.size())
			{
				const QString text = fromUtf8(sim_->assembly[index]);
				if (!text.isEmpty()) return text;
			}
			return QString("0x%1").arg(sim_->history[section].IR, 0, 16);
		}
		if (role == Qt::FontRole)
			return monospaceFont(9);
		if (role == Qt::TextAlignmentRole)
			return static_cast<int>(Qt::AlignLeft | Qt::AlignVCenter);
		return QVariant();
	}

private:
	Simulator* sim_;
	unsigned veryStart_ = 0;
};

class CyclesDelegate : public QStyledItemDelegate
{
public:
	using QStyledItemDelegate::QStyledItemDelegate;

	QSize sizeHint(const QStyleOptionViewItem&, const QModelIndex&) const override
	{
		return QSize(CycleColumnWidth, CycleRowHeight);
	}

	void paint(QPainter* painter, const QStyleOptionViewItem& option,
	           const QModelIndex& index) const override
	{
		QRect rect = option.rect;
		painter->fillRect(rect, Qt::white);

		const int stage = index.data(CyclesModel::StageRole).toInt();
		if (stage == 0) return;

		painter->fillRect(rect, cycleStageColor(stage));
		painter->setPen(Qt::black);
		painter->setBrush(Qt::NoBrush);
		painter->drawRect(QRectF(rect));

		const QString label = index.data(CyclesModel::LabelRole).toString();
		if (label.isEmpty()) return;

		QFont font = uiFont();
		font.setPixelSize(11);
		painter->setFont(font);
		painter->drawText(rect.adjusted(3, 0, -1, 0),
		                  Qt::AlignLeft | Qt::AlignVCenter, label);
	}
};

CyclesView::CyclesView(Simulator* sim, QWidget* parent)
	: QTableView(parent),
	  sim_(sim),
	  model_(new CyclesModel(sim, this)),
	  cornerLabel_(new QLabel("Instrucción", this))
{
	setModel(model_);
	setItemDelegate(new CyclesDelegate(this));
	setShowGrid(false);
	setWordWrap(false);
	setTextElideMode(Qt::ElideRight);
	setSelectionMode(QAbstractItemView::NoSelection);
	setEditTriggers(QAbstractItemView::NoEditTriggers);
	setAlternatingRowColors(false);
	setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
	setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
	setStyleSheet("QTableView { background: white; }");

	horizontalHeader()->setSectionResizeMode(QHeaderView::Fixed);
	horizontalHeader()->setDefaultSectionSize(CycleColumnWidth);
	horizontalHeader()->setMinimumSectionSize(CycleColumnWidth);
	horizontalHeader()->setSectionsClickable(false);
	horizontalHeader()->setFixedHeight(20);
	horizontalHeader()->setFont(monospaceFont(8));

	verticalHeader()->setSectionResizeMode(QHeaderView::Fixed);
	verticalHeader()->setDefaultSectionSize(CycleRowHeight);
	verticalHeader()->setMinimumSectionSize(CycleRowHeight);
	verticalHeader()->setSectionsClickable(false);
	verticalHeader()->setFixedWidth(190);
	verticalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
	verticalHeader()->setFont(monospaceFont(9));

	cornerLabel_->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
	cornerLabel_->setContentsMargins(4, 0, 0, 0);
	cornerLabel_->setStyleSheet(
		"QLabel { background: palette(button); color: palette(button-text);"
		" border-right: 1px solid palette(mid);"
		" border-bottom: 1px solid palette(mid); }");
	cornerLabel_->raise();

	refresh(false);
}

void CyclesView::updateCorner()
{
	if (!cornerLabel_) return;
	cornerLabel_->setGeometry(0, 0, qMax(1, verticalHeader()->width()),
	                          qMax(1, horizontalHeader()->height()));
	cornerLabel_->raise();
}

void CyclesView::resizeEvent(QResizeEvent* event)
{
	QTableView::resizeEvent(event);
	updateCorner();
}

void CyclesView::showEvent(QShowEvent* event)
{
	QTableView::showEvent(event);
	updateCorner();
}

void CyclesView::refresh(bool follow)
{
	const int oldH = horizontalScrollBar()->value();
	const int oldV = verticalScrollBar()->value();

	model_->refresh();
	for (int row = 0; row < model_->rowCount(QModelIndex()); ++row)
		verticalHeader()->resizeSection(row, CycleRowHeight);
	verticalHeader()->setDefaultSectionSize(CycleRowHeight);

	if (follow)
	{
		horizontalScrollBar()->setValue(horizontalScrollBar()->maximum());
		verticalScrollBar()->setValue(verticalScrollBar()->maximum());
	}
	else
	{
		horizontalScrollBar()->setValue(
			qMin(oldH, horizontalScrollBar()->maximum()));
		verticalScrollBar()->setValue(
			qMin(oldV, verticalScrollBar()->maximum()));
	}
	updateCorner();
}

// ===========================================================================
// Instructions view
// ===========================================================================

class InstructionsCanvas : public QWidget
{
public:
	explicit InstructionsCanvas(Simulator* sim)
		: QWidget(nullptr), sim_(sim)
	{
		setAttribute(Qt::WA_OpaquePaintEvent);
	}

	int lineHeight() const
	{
		return QFontMetrics(monospaceFont(10)).height() + 2;
	}

	void refreshCanvas()
	{
		const int lh = lineHeight();
		setFixedSize(700, qMax(20, static_cast<int>(sim_->entries) * lh + 10));
		update();
	}

protected:
	void paintEvent(QPaintEvent* event) override
	{
		QPainter p(this);
		p.fillRect(event->rect(), Qt::white);
		p.setFont(monospaceFont(10));
		QFontMetrics fm(p.font());
		const int lh = lineHeight();
		const int first = qMax(0, event->rect().top() / lh);
		const int last = qMin(static_cast<int>(sim_->entries) - 1,
		                      event->rect().bottom() / lh + 1);

		for (int i = first; i <= last; ++i)
		{
			unsigned index = sim_->history[i].IR / 4;
			QString text = index < sim_->assembly.size()
				? fromUtf8(sim_->assembly[index]) : QString();
			const unsigned now = sim_->cycles >= sim_->history[i].start_cycle
				? sim_->cycles - sim_->history[i].start_cycle : 500;
			int cause = 0;
			if (now < 500)
				cause = sim_->history[i].status[now].cause;

			if (cause == RAW || cause == WAW || cause == STRUCTURAL)
				p.setPen(mipsColor(MIPS_BLUE));
			else if (cause == STALLED)
				p.setPen(mipsColor(MIPS_GREY));
			else
				p.setPen(Qt::black);
			p.drawText(5, i * lh + fm.ascent() + 1, text);
		}
	}

private:
	Simulator* sim_;
};

InstructionsView::InstructionsView(Simulator* sim, QWidget* parent)
	: QScrollArea(parent),
	  sim_(sim),
	  canvas_(new InstructionsCanvas(sim))
{
	setWidgetResizable(false);
	setFrameShape(QFrame::NoFrame);
	setMinimumSize(240, 160);
	setWidget(canvas_);
}

void InstructionsView::refresh(bool follow)
{
	canvas_->refreshCanvas();
	if (follow)
		verticalScrollBar()->setValue(verticalScrollBar()->maximum());
}

// ===========================================================================
// I/O view
// ===========================================================================

class IOCanvas : public QWidget
{
public:
	IOCanvas(Simulator* sim, IOView* view)
		: QWidget(nullptr), sim_(sim), view_(view)
	{
		setAttribute(Qt::WA_OpaquePaintEvent);
		setFocusPolicy(Qt::StrongFocus);
	}

	int lineHeight()
	{
		return QFontMetrics(monospaceFont(9)).height();
	}

	int charWidth()
	{
		int width = QFontMetrics(monospaceFont(9)).horizontalAdvance(QLatin1Char('M'));
		return qMax(7, width);
	}

	void refreshCanvas()
	{
		const int cw = charWidth();
		const int lh = lineHeight();
		const int width = qMax(640, 82 * cw);
		const int height = qMax(440, static_cast<int>(sim_->cpu.nlines + 2) * lh + 16);
		if (size() != QSize(width, height))
			setFixedSize(width, height);
		update();
	}

protected:
	void paintEvent(QPaintEvent* event) override
	{
		QPainter p(this);
		p.fillRect(event->rect(), Qt::white);

		const int cw = charWidth();
		const int lh = lineHeight();
		const int originX = 200;
		const int originY = 10;
		const int cell = 8;
		const int size = GSXY * cell;

		if (sim_->cpu.drawit)
		{
			p.setPen(Qt::black);
			p.setBrush(Qt::NoBrush);
			p.drawRect(originX, originY, size + 1, size + 1);
			for (int i = 0; i <= size; i += cell)
			{
				p.drawLine(originX, originY + i, originX + size, originY + i);
				p.drawLine(originX + i, originY, originX + i, originY + size);
			}
			for (int i = 0; i < GSXY * GSXY; ++i)
			{
				if (sim_->cpu.screen[i] == MIPS_WHITE) continue;
				const int x = i % GSXY;
				const int y = GSXY - 1 - i / GSXY;
				p.fillRect(originX + cell * x, originY + cell * y,
				           cell + 1, cell + 1, mipsColor(sim_->cpu.screen[i]));
			}
		}

		QFont font = monospaceFont(9);
		p.setFont(font);
		QFontMetrics fm(font);
		QString terminal = fromUtf8(sim_->cpu.Terminal);
		const QStringList lines = terminal.split(QLatin1Char('\n'));
		int lineIndex = 0;
		for (const auto& line : lines)
		{
			p.drawText(2, lineIndex * lh + fm.ascent(), line);
			++lineIndex;
		}

		if (sim_->cpu.keyboard == 1)
		{
			const int x = 2 + static_cast<int>(sim_->cpu.ncols) * cw;
			const int y = static_cast<int>(sim_->cpu.nlines) * lh + 2;
			p.fillRect(x, y, 2, qMax(2, lh - 2), Qt::black);
		}
	}

	void keyPressEvent(QKeyEvent* event) override
	{
		if (!sim_->waitingForInput())
		{
			QWidget::keyPressEvent(event);
			return;
		}

		int ch = -1;
		if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter)
			ch = 13;
		else if (event->key() == Qt::Key_Backspace)
			ch = 8;
		else
		{
			const QString text = event->text();
			if (!text.isEmpty())
				ch = text.at(0).unicode() & 0xff;
		}

		if (ch < 0)
		{
			QWidget::keyPressEvent(event);
			return;
		}

		const bool resume = sim_->inputChar(static_cast<unsigned int>(ch));
		view_->refresh();
		view_->notifyInputChanged();
		if (resume)
			view_->notifyInputReady();
	}

	void mousePressEvent(QMouseEvent*) override
	{
		setFocus(Qt::MouseFocusReason);
	}

private:
	Simulator* sim_;
	IOView* view_;
};

IOView::IOView(Simulator* sim, QWidget* parent)
	: QScrollArea(parent),
	  sim_(sim),
	  canvas_(new IOCanvas(sim, this)),
	  lastNLines_(0)
{
	setWidgetResizable(false);
	setFrameShape(QFrame::NoFrame);
	setFocusPolicy(Qt::StrongFocus);
	setMinimumSize(280, 180);
	setWidget(canvas_);
	setFocusProxy(canvas_);
}

void IOView::refresh()
{
	canvas_->refreshCanvas();
	if (!sim_->cpu.drawit && sim_->cpu.nlines != lastNLines_)
	{
		const int textHeight = static_cast<int>(sim_->cpu.nlines + 2) * canvas_->lineHeight();
		if (textHeight > viewport()->height())
			verticalScrollBar()->setValue(verticalScrollBar()->maximum());
		else
			verticalScrollBar()->setValue(0);
		lastNLines_ = sim_->cpu.nlines;
	}
	canvas_->update();
}

void IOView::focusInput()
{
	canvas_->setFocus(Qt::OtherFocusReason);
}

void IOView::notifyInputReady()
{
	emit inputReady();
}

void IOView::notifyInputChanged()
{
	emit inputChanged();
}

} // namespace qtmips64
