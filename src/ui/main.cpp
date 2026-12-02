// QtMips64: port portable a Qt6 de WinMIPS64.
// Proyecto original: Mike Scott y Andoni Zubimendi.

#include "mainwindow.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QIcon>
#include <QSettings>
#include <QLibraryInfo>
#include <QTranslator>

#include <clocale>

using namespace qtmips64;

int main(int argc, char* argv[])
{
	const QApplication app(argc, argv);
	// translators live for the whole application lifetime
	std::setlocale(LC_NUMERIC, "C");

	QString language = qEnvironmentVariable("QTMIPS64_LANG");
	if (language.isEmpty())
	{
		QSettings settings;
		language = settings.value("ui/language").toString();
	}
	if (language.isEmpty())
		language = QLocale::system().name().section('_', 0, 0);
	QTranslator qtTranslator;
	const QString translationsPath = QLibraryInfo::path(QLibraryInfo::TranslationsPath);
	if (qtTranslator.load(QString("qtbase_%1").arg(language), translationsPath) ||
	    qtTranslator.load(QString("qt_%1").arg(language), translationsPath))
		QApplication::installTranslator(&qtTranslator);

	QTranslator appTranslator;
	if (appTranslator.load(QString(":/i18n/QtMips64_%1.qm").arg(language)))
		QApplication::installTranslator(&appTranslator);
	QApplication::setApplicationName("QtMips64");
	QApplication::setOrganizationName("QtMips64");
	QApplication::setApplicationDisplayName("QtMips64");
	QApplication::setApplicationVersion("1.5.0");

	const QIcon icon(":/qtmips64.png");
	if (!icon.isNull())
		QApplication::setWindowIcon(icon);

	QCommandLineParser parser;
	parser.setApplicationDescription("QtMips64 - MIPS64 Processor Simulator (Qt6 port of WinMIPS64)");
	parser.addHelpOption();
	parser.addVersionOption();
	parser.addPositionalArgument("file", "MIPS64 program (.s) to load.", "[file]");
	parser.process(app);

	const QStringList args = parser.positionalArguments();
	const QString initialFile = args.isEmpty() ? QString() : args.first();

	MainWindow window(initialFile);
	window.showMaximized();
	if (!icon.isNull())
		window.setWindowIcon(icon);
	return app.exec();
}
