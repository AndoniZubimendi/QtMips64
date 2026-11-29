// QtMips64: port portable a Qt6 de WinMIPS64.
// Proyecto original: Mike Scott y Andoni Zubimendi.

#include "mainwindow.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QIcon>
#include <QLibraryInfo>
#include <QTranslator>

#include <clocale>

using namespace qtmips64;

int main(int argc, char* argv[])
{
	const QApplication app(argc, argv);
	std::setlocale(LC_NUMERIC, "C");

	QTranslator qtTranslator;
	const QString translationsPath = QLibraryInfo::path(QLibraryInfo::TranslationsPath);
	if (qtTranslator.load("qtbase_es", translationsPath) ||
	    qtTranslator.load("qt_es", translationsPath))
		QApplication::installTranslator(&qtTranslator);
	QApplication::setApplicationName("QtMips64");
	QApplication::setOrganizationName("QtMips64");
	QApplication::setApplicationDisplayName("QtMips64");
	QApplication::setApplicationVersion("1.2.0");

	const QIcon icon(":/qtmips64.png");
	if (!icon.isNull())
		QApplication::setWindowIcon(icon);

	QCommandLineParser parser;
	parser.setApplicationDescription("QtMips64 - Simulador de Procesador MIPS64 (port Qt6 de WinMIPS64)");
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
