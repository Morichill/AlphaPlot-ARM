/* This file is part of AlphaPlot.

   Copyright 2006 by Ion Vasilief, Tilman Benkert
   Copyright 2016, Arun Narayanankutty <n.arun.lifescience@gmail.com>

   AlphaPlot is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.
   AlphaPlot is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.
   You should have received a copy of the GNU General Public License
   along with AlphaPlot.  If not, see <http://www.gnu.org/licenses/>.

   Description : AlphaPlot main function
*/

#include <QApplication>
#include <QDir>
#include <QFileInfo>
#include <QLibraryInfo>
#include <QLocale>
#include <QMessageBox>
#include <QSplashScreen>
#include <QSysInfo>
#include <QTimer>
#include <QTranslator>
#include <QtGlobal>
#include <cstdio>
#include <cstdlib>
#include <typeinfo>

#include "3Dplot/Layout3D.h"
#include "ApplicationWindow.h"
#include "RegressionChecks.h"
#include "Table.h"
#include "core/IconLoader.h"
#include "globals.h"
#include "scripting/MyParser.h"

/*page style Coding Style
  The following rules are not used everywhere (yet), but are
  intended as guidelines for new code and eventually old code
  should be adapted as well.

  - Files use Unix-style line endings ("\n").
  - Class names start with a capital letter, object/variable
    names with a lower case letter.
  - Methods and functions are named likeThis(), variables
    likeThis and instance variables are prefixed with "d_".
  - Property access methods use Qt style: property() and
    setProperty().
  - Every file should be named exactly like the class inside
    and there should be only one class per file, with the
    exception of really short classes like LayerButton.
  - For indentations, spacess are preferred because they allow
    everyone to choose the indentation depth for him/herself.
    we prefer Qt Creator as an IDE editor for this project or
    if you prefer text editor then, Sublime text editor should
    be appropriate. we prefer monokai color scheme.
    General format used through out the project should be
    Google style(clang format) with a line wrap of 80 characters.
*/

struct Application : public QApplication {
  Q_DECLARE_TR_FUNCTIONS(Application)

 public:
  Application(int& argc, char** argv);

  // catch exception, and display their contents as msg box.
  bool notify(QObject* receiver, QEvent* event);
};

Application::Application(int& argc, char** argv) : QApplication(argc, argv) {}

bool Application::notify(QObject* receiver, QEvent* event) {
  {
    try {
      return QApplication::notify(receiver, event);
    } catch (const std::exception& e) {
      QMessageBox::critical(nullptr, tr("Error!"),
                            tr("Error ") + e.what() + tr(" sending event ") +
                                typeid(*event).name() + tr(" to object ") +
                                qPrintable(receiver->objectName()) + " \"" +
                                typeid(*receiver).name() + "\"");
    } catch (...) /* shouldn't happen..*/ {
      QMessageBox::critical(nullptr, tr("Error!"),
                            tr("Error <unknown> sending event") +
                                typeid(*event).name() + tr(" to object ") +
                                qPrintable(receiver->objectName()) + " \"" +
                                typeid(*receiver).name() + "\"");
    }
    // qFatal aborts, so this isn't really necessary.
    return false;
  }
}

// Custom message handler for total control
void logOutput(QtMsgType type, const QMessageLogContext& context,
               const QString& msg) {
  QByteArray localMsg = msg.toLocal8Bit();
  const char* file = context.file ? context.file : "";
  const char* function = context.function ? context.function : "";
  switch (type) {
    case QtDebugMsg:
      fprintf(stderr, "Debug: %s (%s:%u, %s)\n", localMsg.constData(),
              file, context.line, function);
      break;
    case QtInfoMsg:
      fprintf(stderr, "Info: %s (%s:%u, %s)\n", localMsg.constData(),
              file, context.line, function);
      break;
    case QtWarningMsg:
      fprintf(stderr, "Warning: %s (%s:%u, %s)\n", localMsg.constData(),
              file, context.line, function);
      break;
    case QtCriticalMsg:
      fprintf(stderr, "Critical: %s (%s:%u, %s)\n", localMsg.constData(),
              file, context.line, function);
      break;
    case QtFatalMsg:
      fprintf(stderr, "Fatal: %s (%s:%u, %s)\n", localMsg.constData(),
              file, context.line, function);
      abort();
  }
}

static void loadTranslations(QApplication& app, const QStringList& args,
                             QTranslator& appTranslator,
                             QTranslator& qtTranslator) {
  // Keep the Qt button labels in the app catalogs as a fallback for kits that
  // do not ship qtbase catalogs for every AlphaPlot language.
  [[maybe_unused]] static constexpr const char* standardButtonLabels[] = {
      QT_TRANSLATE_NOOP("QPlatformTheme", "OK"),
      QT_TRANSLATE_NOOP("QPlatformTheme", "Save"),
      QT_TRANSLATE_NOOP("QPlatformTheme", "Save All"),
      QT_TRANSLATE_NOOP("QPlatformTheme", "Open"),
      QT_TRANSLATE_NOOP("QPlatformTheme", "&Yes"),
      QT_TRANSLATE_NOOP("QPlatformTheme", "Yes to &All"),
      QT_TRANSLATE_NOOP("QPlatformTheme", "&No"),
      QT_TRANSLATE_NOOP("QPlatformTheme", "N&o to All"),
      QT_TRANSLATE_NOOP("QPlatformTheme", "Abort"),
      QT_TRANSLATE_NOOP("QPlatformTheme", "Retry"),
      QT_TRANSLATE_NOOP("QPlatformTheme", "Ignore"),
      QT_TRANSLATE_NOOP("QPlatformTheme", "Close"),
      QT_TRANSLATE_NOOP("QPlatformTheme", "Cancel"),
      QT_TRANSLATE_NOOP("QPlatformTheme", "Discard"),
      QT_TRANSLATE_NOOP("QPlatformTheme", "Help"),
      QT_TRANSLATE_NOOP("QPlatformTheme", "Apply"),
      QT_TRANSLATE_NOOP("QPlatformTheme", "Reset"),
      QT_TRANSLATE_NOOP("QPlatformTheme", "Restore Defaults"),
  };

  QStringList directories{app.applicationDirPath() + "/translations"};
#ifdef TS_PATH
  directories.append(TS_PATH);
#endif
  directories.append(":/translations");
  directories.removeDuplicates();

  QStringList locales{"en"};
  for (const QString& path : directories) {
    const auto files = QDir(path).entryList({"alphaplot_*.qm"}, QDir::Files);
    for (const QString& file : files)
      locales.append(QFileInfo(file).completeBaseName().mid(10));
  }
  locales.removeDuplicates();
  locales.sort();
  AlphaPlot::setLocales(locales);

  QString language = AlphaPlot::savedInterfaceLanguage();
  for (const QString& arg : args) {
    if (arg.startsWith("--lang=") || arg.startsWith("-l=")) {
      const QString requested = arg.section('=', 1).trimmed();
      if (locales.contains(requested)) language = requested;
    }
  }

  if (language == "en") return;
  for (const QString& path : directories) {
    if (appTranslator.load("alphaplot_" + language + ".qm", path)) {
      app.installTranslator(&appTranslator);
      break;
    }
  }

  const QLocale locale(language == "cs-alt" ? "cs" : language);
  const QString qtPath = QLibraryInfo::path(QLibraryInfo::TranslationsPath);
  if (qtTranslator.load(locale, "qtbase", "_", qtPath) ||
      qtTranslator.load(locale, "qtbase", "_",
                        app.applicationDirPath() + "/translations") ||
      qtTranslator.load(locale, "qt", "_",
                        app.applicationDirPath() + "/translations/qt"))
    app.installTranslator(&qtTranslator);
}

int main(int argc, char** argv) {
  qInstallMessageHandler(logOutput);

  // The Qt 6 Data Visualization module requires the OpenGL RHI backend.
  if (!qEnvironmentVariableIsSet("QSG_RHI_BACKEND"))
    qputenv("QSG_RHI_BACKEND", "opengl");

#if defined(Q_OS_LINUX) || defined(Q_OS_FREEBSD)
  // Prefer X11 when available because Qt Data Visualization needs OpenGL.
  if (!qEnvironmentVariableIsSet("QT_QPA_PLATFORM") &&
      !qEnvironmentVariableIsEmpty("DISPLAY"))
    qputenv("QT_QPA_PLATFORM", "xcb");
#endif

  Application* app = new Application(argc, argv);

  // icon initiation (mandatory)
  IconLoader::init();
  IconLoader::lumen_ =
      IconLoader::isLight(app->palette().color(QPalette::Window));

  QStringList args = app->arguments();
  args.removeFirst();  // remove application name
  const QString smokeTestPrefix = "--smoke-test=";
  const bool smokeTest =
      !args.isEmpty() && args.first().startsWith(smokeTestPrefix);

  app->setApplicationName("AlphaPlot");
  app->setApplicationVersion(AlphaPlot::versionString());
  app->setOrganizationName(smokeTest ? "AlphaPlot Smoke Test" : "AlphaPlot");
  app->setOrganizationDomain(smokeTest ? "smoke.alphaplot.invalid"
                                       : "alphaplot.sourceforge.net");

  QTranslator appTranslator;
  QTranslator qtTranslator;
  loadTranslations(*app, args, appTranslator, qtTranslator);

  QSplashScreen splash(QPixmap(":/splash/splash.png"));
  if (args.isEmpty()) {
    splash.show();
    app->processEvents();
  }

  ApplicationWindow* mw = new ApplicationWindow();
  mw->applyUserSettings();
  auto* table = mw->newTable();
  mw->savedProject();

  if (smokeTest) {
    const QString architecture = args.first().mid(smokeTestPrefix.size());
    const QString builtArchitecture = QSysInfo::buildCpuArchitecture();
    bool success = architecture == builtArchitecture;
    if (!success)
      qCritical("Expected %s, built %s", qPrintable(architecture), qPrintable(builtArchitecture));
    if (!table || table->numRows() < 1 || table->numCols() < 1) {
      qCritical("The initial table has no editable cells");
      success = false;
    } else {
      constexpr double testValue = 42.25;
      table->setCellValue(0, 0, testValue);
      if (table->cell(0, 0) != testValue) {
        qCritical("The initial table did not preserve the numeric value");
        success = false;
      }
    }
    const QString fileMenu = QCoreApplication::translate("ApplicationWindow", "&File");
    const QStringList requiredLocales{"ru", "be", "zh", "de", "fr", "ja", "my", "hi"};
    for (const QString& code : requiredLocales) {
      QTranslator catalog;
      if (!catalog.load(":/translations/alphaplot_" + code + ".qm") ||
          catalog.isEmpty()) {
        qCritical("Missing embedded translations for %s", qPrintable(code));
        success = false;
        continue;
      }
      const QString expected = catalog.translate("ApplicationWindow", "&File");
      const QString cancel = catalog.translate("QPlatformTheme", "Cancel");
      const QString currentCancel = QCoreApplication::translate("QPlatformTheme", "Cancel");
      if (args.contains("--lang=" + code) &&
          (expected.isEmpty() || expected == "&File" || fileMenu != expected ||
           cancel.isEmpty() || currentCancel == "Cancel")) {
        qCritical("The requested locale was not applied: %s", qPrintable(code));
        success = false;
      }
    }
    if (args.contains("--lang=en") && fileMenu != "&File") {
      qCritical("English did not use the source string");
      success = false;
    }
    if (args.contains("--check-project")) {
      app->setQuitOnLastWindowClosed(false);
      QTimer::singleShot(0, mw, [app, mw] {
        qInfo("Opening the main window");
        mw->show();
        const bool opened = mw->isVisible() && mw->windowHandle();
        if (!opened)
          qCritical("The main window could not be opened");
        const bool passed = opened && RegressionChecks::projectRoundTrip(*mw);
        // A test window can contain unsaved data. Hide it before exiting the
        // native event loop so system termination cannot prompt to save it.
        mw->hide();
        QTimer::singleShot(0, app, [app, passed] {
          qInfo("Project regression completed, exiting the event loop");
          app->exit(passed ? EXIT_SUCCESS : EXIT_FAILURE);
        });
      });
      success = app->exec() == EXIT_SUCCESS && success;
      qInfo("Project regression event loop exited");
    }
    if (args.contains("--check-import"))
      success = RegressionChecks::delimitedImport() && success;
    if (args.contains("--check-pdf"))
      success = RegressionChecks::plotPdf(*mw) && success;
    if (args.contains("--check-3d")) {
      mw->show();
      app->processEvents();
      MyParser parser;
      const QString function = parser.GetArgSep() == ';' ? "max(x*y;0,5)"
                                                         : "max(x*y,0.5)";
      auto* layout = mw->newPlot3D(function, -1, 1, -1, 1, -1, 1);
      auto* graph = layout ? layout->getAbstractGraph() : nullptr;
      app->processEvents();
      if (!graph || !graph->hasContext() ||
          graph->renderToImage(0, QSize(320, 240)).isNull()) {
        qCritical("Unable to render a 3D surface using OpenGL");
        success = false;
      }
    }
    delete mw;
    return success ? EXIT_SUCCESS : EXIT_FAILURE;
  }

#ifdef SEARCH_FOR_UPDATES
  if (mw->autoSearchUpdates) {
    mw->autoSearchUpdatesRequest = true;
    mw->searchForUpdates();
  }
#endif
  mw->parseCommandLineArguments(args);

  mw->activateWindow();
  if (splash.isVisible()) splash.finish(mw);

  app->connect(app, &Application::lastWindowClosed, app, &Application::quit);
  return app->exec();
}
