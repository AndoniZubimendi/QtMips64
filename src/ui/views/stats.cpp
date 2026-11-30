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
	html += "<span style=\"color:#c00000;font-weight:bold;\"> " + tr("Execution") + "</span>\n";
	html += QString(" %1 %2\n")
		.arg(stats.cycles)
		.arg(stats.cycles == 1 ? tr("Cycle") : tr("Cycles"));
	html += QString(" %1 %2\n")
		.arg(stats.instructions)
		.arg(stats.instructions == 1 ? tr("Instruction") : tr("Instructions"));
	if (stats.instructions > 0)
	{
		html += QString(" %1 " + tr("Cycles Per Instruction (CPI)") + "\n")
			.arg(QString::number(static_cast<double>(stats.cycles) /
			                     stats.instructions, 'f', 3));
	}

	html += "<span style=\"color:#c00000;font-weight:bold;\"> " + tr("Stalls") + "</span>\n";
	html += QString(" %1 %2\n").arg(stats.raw_stalls)
		.arg(stats.raw_stalls == 1 ? tr("RAW Stall") : tr("RAW Stalls"));
	html += QString(" %1 %2\n").arg(stats.waw_stalls)
		.arg(stats.waw_stalls == 1 ? tr("WAW Stall") : tr("WAW Stalls"));
	html += QString(" %1 %2\n").arg(stats.war_stalls)
		.arg(stats.war_stalls == 1 ? tr("WAR Stall") : tr("WAR Stalls"));
	html += QString(" %1 %2\n").arg(stats.structural_stalls)
		.arg(stats.structural_stalls == 1 ? tr("Structural Stall") : tr("Structural Stalls"));
	html += QString(" %1 %2\n").arg(stats.branch_taken_stalls)
		.arg(stats.branch_taken_stalls == 1 ? tr("Branch Taken Stall") : tr("Branch Taken Stalls"));
	html += QString(" %1 %2\n").arg(stats.branch_misprediction_stalls)
		.arg(stats.branch_misprediction_stalls == 1 ? tr("Branch Misprediction Stall") : tr("Branch Misprediction Stalls"));

	html += "<span style=\"color:#c00000;font-weight:bold;\"> " + tr("Code Size") + "</span>\n";
	html += QString(" %1 Bytes\n").arg(sim_->assembledCodeSize());
	html += "</pre>";

	setHtml(html);
}


} // namespace qtmips64
