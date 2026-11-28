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
	html += QString(" %1 Bytes\n").arg(sim_->assembledCodeSize());
	html += "</pre>";

	setHtml(html);
}


} // namespace qtmips64
