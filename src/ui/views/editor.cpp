// QtMips64 - port portable a Qt6 de WinMIPS64.
#include "views.h"

#include <QFile>
#include <QTextStream>

namespace qtmips64 {

EditorView::EditorView(QWidget* parent)
	: QPlainTextEdit(parent)
{
	setFont(QFont("Monospace", 10));
	setTabStopDistance(40);
	setLineWrapMode(QPlainTextEdit::NoWrap);
}

void EditorView::loadFromFile(const QString& path)
{
	QFile file(path);
	if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) return;
	QTextStream in(&file);
	setPlainText(in.readAll());
	file.close();
	filePath_ = path;
	document()->setModified(false);
	emit fileChanged(path);
}

bool EditorView::saveToFile(const QString& path)
{
	QFile file(path);
	if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) return false;
	QTextStream out(&file);
	out << toPlainText();
	file.close();
	filePath_ = path;
	document()->setModified(false);
	emit fileChanged(path);
	return true;
}

} // namespace qtmips64
