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
	const SimulationStats& stats = sim_->stats();

	QString html;
	html += "<pre style=\"font-family:'DejaVu Sans Mono','Courier New',monospace; margin:4px;\">";
	html += "<span style=\"color:#c00000;font-weight:bold;\"> Ejecución</span>\n";
	html += QString(" %1 %2\n")
		.arg(stats.cycles)
		.arg(stats.cycles == 1 ? "Ciclo" : "Ciclos");
	html += QString(" %1 %2\n")
		.arg(stats.instructions)
		.arg(stats.instructions == 1 ? "Instrucción" : "Instrucciones");
	if (stats.instructions > 0)
	{
		html += QString(" %1 Ciclos Por Instrucción (CPI)\n")
			.arg(QString::number(static_cast<double>(stats.cycles) /
			                     stats.instructions, 'f', 3));
	}

	html += "<span style=\"color:#c00000;font-weight:bold;\"> Atascos</span>\n";
	html += QString(" %1 %2\n").arg(stats.raw_stalls)
		.arg(stats.raw_stalls == 1 ? "Atasco RAW" : "Atascos RAW");
	html += QString(" %1 %2\n").arg(stats.waw_stalls)
		.arg(stats.waw_stalls == 1 ? "Atasco WAW" : "Atascos WAW");
	html += QString(" %1 %2\n").arg(stats.war_stalls)
		.arg(stats.war_stalls == 1 ? "Atasco WAR" : "Atascos WAR");
	html += QString(" %1 %2\n").arg(stats.structural_stalls)
		.arg(stats.structural_stalls == 1 ? "Atasco Estructural" : "Atascos Estructurales");
	html += QString(" %1 %2\n").arg(stats.branch_taken_stalls)
		.arg(stats.branch_taken_stalls == 1 ? "Atasco Branch Taken" : "Atascos Branch Taken");
	html += QString(" %1 %2\n").arg(stats.branch_misprediction_stalls)
		.arg(stats.branch_misprediction_stalls == 1 ? "Atasco Branch Misprediction" : "Atascos Branch Misprediction");

	html += "<span style=\"color:#c00000;font-weight:bold;\"> Tamaño del Código</span>\n";
	html += QString(" %1 Bytes\n").arg(sim_->assembledCodeSize());
	html += "</pre>";

	setHtml(html);
}


} // namespace qtmips64
