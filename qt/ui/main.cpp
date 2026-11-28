#include "mainwindow.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QIcon>
#include <QLibraryInfo>
#include <QTranslator>

#include <clocale>

int main(int argc, char* argv[])
{
	QApplication app(argc, argv);
	std::setlocale(LC_NUMERIC, "C");

	QTranslator qtTranslator;
	if (qtTranslator.load("qtbase_es", QLibraryInfo::path(QLibraryInfo::TranslationsPath)))
		QApplication::installTranslator(&qtTranslator);
	QApplication::setApplicationName("WinMIPS64");
	QApplication::setOrganizationName("WinMIPS64");
	QApplication::setApplicationDisplayName("WinMIPS64");
	QApplication::setApplicationVersion("1.60-qt");

	const QIcon icon(":/winmips64.ico");
	if (!icon.isNull())
		QApplication::setWindowIcon(icon);

	QCommandLineParser parser;
	parser.setApplicationDescription("WinMIPS64 - Simulador de Procesador MIPS64 (Qt6)");
	parser.addHelpOption();
	parser.addVersionOption();
	parser.addPositionalArgument("archivo", "Programa MIPS64 (.s) a cargar.", "[archivo]");
	parser.process(app);

	const QStringList args = parser.positionalArguments();
	const QString initialFile = args.isEmpty() ? QString() : args.first();

	MainWindow window(initialFile);
	window.showMaximized();
	if (!icon.isNull())
		window.setWindowIcon(icon);
	return app.exec();
}
