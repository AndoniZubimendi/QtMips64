// QtMips64 - port portable a Qt6 de WinMIPS64.
#include "views.h"

#include "dialogs.h"
#include "history.h"
#include "simulator.h"
#include "ui_utils.h"
#include "views_common.h"

#include <QAbstractTableModel>
#include <QFontMetrics>
#include <QHeaderView>
#include <QKeyEvent>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QScrollBar>
#include <QStringList>
#include <QStyledItemDelegate>
#include <QTransform>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace qtmips64 {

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
	                 const QPointF& titlePos, const bool active,
	                 const QColor& activeColor, const QString& mnemonic,
	                 const QPointF& mnemonicPos) {
		p.setPen(Qt::black);
		p.setBrush(active ? activeColor : QColor(Qt::white));
		p.drawRect(rectBox);
		drawLabel(titlePos, title, labelFont, Qt::black);
		if (active && !mnemonic.isEmpty())
			drawLabel(mnemonicPos, mnemonic, mnemonicFont, mipsColor(MIPS_BLUE));
	};

	const unsigned cycle = sim_->stats().cycles;
	const History& history = sim_->history();
	const auto historyAddress = [&](const Stage wanted, const int substage,
	                                WORD32* address) {
		if (cycle == 0) return false;
		for (unsigned i = 0; i < history.entries(); ++i)
		{
			const record& row = history[i];
			const int index = historyIndexForDisplayCycle(row, cycle);
			if (index < 0) continue;
			const entry& cell = row.status[index];
			if (cell.stage != wanted) continue;
			if (substage >= 0 && cell.substage != substage) continue;
			*address = row.IR;
			return true;
		}
		return false;
	};

	WORD32 ifAddress = sim_->cpu().PC;
	bool ifActive = true;
	WORD32 idAddress = 0;
	const bool idActive = historyAddress(Stage::Decode, -1, &idAddress);
	WORD32 exAddress = 0;
	const bool exActive = historyAddress(Stage::IntEx, -1, &exAddress);
	WORD32 memAddress = 0;
	const bool memActive = historyAddress(Stage::Memory, -1, &memAddress);
	WORD32 wbAddress = 0;
	const bool wbActive = historyAddress(Stage::WriteBack, -1, &wbAddress);
	if (cycle > 0)
	{
		ifActive = historyAddress(Stage::Fetch, -1, &ifAddress);
	}

	stage(QRectF(-450, -150, 100, 300), "IF", QPointF(-415, 100),
	      ifActive, mipsColor(MIPS_YELLOW), mnemonicAt(sim_, ifAddress),
	      QPointF(-440, 0));
	stage(QRectF(-300, -150, 100, 300), "ID", QPointF(-270, 100),
	      idActive, mipsColor(MIPS_CYAN), mnemonicAt(sim_, idAddress),
	      QPointF(-290, 0));
	stage(QRectF(-50, 400, 100, 300), "EX", QPointF(-20, 640),
	      exActive, mipsColor(MIPS_RED), mnemonicAt(sim_, exAddress),
	      QPointF(-40, 520));
	stage(QRectF(200, -150, 100, 300), "MEM", QPointF(220, 100),
	      memActive, mipsColor(MIPS_GREEN), mnemonicAt(sim_, memAddress),
	      QPointF(210, 0));
	stage(QRectF(350, -150, 100, 300), "WB", QPointF(375, 100),
	      wbActive, mipsColor(MIPS_MAGENTA), mnemonicAt(sim_, wbAddress),
	      QPointF(360, 0));

	p.setPen(Qt::black);
	p.drawLine(QPointF(-350, 0), QPointF(-300, 0));
	p.drawLine(QPointF(-200, 100), QPointF(-50, 550));
	p.drawLine(QPointF(50, 550), QPointF(200, 100));
	p.drawLine(QPointF(300, 0), QPointF(350, 0));

	double unit = 100.0 / std::max(1, static_cast<int>(sim_->mulLatency()));
	double shift = unit / 2.0;
	p.drawLine(QPointF(-200, 65), QPointF(-150 + shift, 100));
	for (int i = 0; i < static_cast<int>(sim_->mulLatency()) && i < 10; ++i)
	{
		QRectF box(-150 + 3.0 * i * unit + shift, 0, 2.0 * unit, 200);
		WORD32 fpAddress = 0;
		const bool active = historyAddress(Stage::MulEx, i, &fpAddress);
		p.setBrush(active ? mipsColor(MIPS_DCYAN) : QColor(Qt::white));
		p.drawRect(box);
		if (i < static_cast<int>(sim_->mulLatency()) - 1)
			p.drawLine(QPointF(-150 + (2 + 3.0 * i) * unit + shift, 100),
			           QPointF(-150 + (3 + 3.0 * i) * unit + shift, 100));
	}
	p.drawLine(QPointF(-150 + (2 + 3.0 * (sim_->mulLatency() - 1)) * unit + shift, 100),
	           QPointF(200, 65));

	unit = 100.0 / std::max(1, static_cast<int>(sim_->addLatency()));
	shift = unit / 2.0;
	p.drawLine(QPointF(-200, -65), QPointF(-150 + shift, -150));
	for (int i = 0; i < static_cast<int>(sim_->addLatency()) && i < 10; ++i)
	{
		QRectF box(-150 + 3.0 * i * unit + shift, -250, 2.0 * unit, 200);
		WORD32 fpAddress = 0;
		const bool active = historyAddress(Stage::AddEx, i, &fpAddress);
		p.setBrush(active ? mipsColor(MIPS_DGREEN) : QColor(Qt::white));
		p.drawRect(box);
		if (i < static_cast<int>(sim_->addLatency()) - 1)
			p.drawLine(QPointF(-150 + (2 + 3.0 * i) * unit + shift, -150),
			           QPointF(-150 + (3 + 3.0 * i) * unit + shift, -150));
	}
	p.drawLine(QPointF(-150 + (2 + 3.0 * (sim_->addLatency() - 1)) * unit + shift, -150),
	           QPointF(200, -65));

	p.drawLine(QPointF(-200, -100), QPointF(-100, -550));
	WORD32 divAddress = 0;
	const bool divActive = historyAddress(Stage::DivEx, -1, &divAddress);
	p.setBrush(divActive ? mipsColor(MIPS_DYELLOW) : QColor(Qt::white));
	p.drawRect(QRectF(-100, -700, 200, 300));
	p.drawLine(QPointF(100, -550), QPointF(200, -100));

	drawLabel(QPointF(-50, 300), "Multiplier", labelFont, Qt::black);
	drawLabel(QPointF(-75, -280), "FP Adder", labelFont, Qt::black);
	drawLabel(QPointF(-60, -500),
	          QString("  DIV  %1").arg(sim_->pipe().div.cycles),
	          labelFont, Qt::black);

	p.restore();
}


} // namespace qtmips64
