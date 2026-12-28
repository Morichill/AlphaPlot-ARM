#include "RegressionChecks.h"

#include <QBuffer>
#include <QFile>
#include <QTemporaryDir>
#include <QtLogging>
#include <memory>

#include "2Dplot/Layout2D.h"
#include "ApplicationWindow.h"
#include "Table.h"
#include "core/AprojHandler.h"
#include "future/core/column/Column.h"
#include "future/table/AsciiTableImportFilter.h"
#include "future/table/future_Table.h"

namespace RegressionChecks {

bool projectRoundTrip(ApplicationWindow &window) {
  QTemporaryDir directory;
  if (!directory.isValid()) {
    qCritical("Cannot create the project test directory");
    return false;
  }

  const QString name = QString::fromUtf8(u8"Café_日本語");
  const QString label = QString::fromUtf8(u8"Значэнне 日本語");
  Table *table = window.newTable(name, 3, 2);
  if (!table) return false;
  table->setColName(0, label);
  table->setCellValue(0, 0, -42.125);
  table->setCellValue(2, 0, 1234567.25);
  table->column(1)->setColumnMode(AlphaPlot::Text);
  table->column(1)->setTextAt(1, label);

  AprojHandler handler(&window);
  for (const QString &suffix : {QString(".aproj"), QString(".aproj.gz")}) {
    const QString fileName = directory.filePath(name + suffix);
    qInfo("Saving project %s", qPrintable(suffix));
    if (!handler.saveproject(fileName, window.projectFolder())) {
      qCritical("Project save failed for %s", qPrintable(suffix));
      return false;
    }

    qInfo("Reopening project %s", qPrintable(suffix));
    std::unique_ptr<ApplicationWindow> reopened(handler.openproject(fileName));
    if (!reopened) {
      qCritical("Project reopen failed for %s", qPrintable(suffix));
      return false;
    }

    Table *restored = nullptr;
    for (Table *candidate : handler.tables(reopened.get())) {
      if (candidate->name() == table->name()) restored = candidate;
    }
    if (!restored || restored->numRows() != 3 || restored->numCols() != 2 ||
        restored->column(0)->name() != label || restored->cell(0, 0) != -42.125 ||
        restored->cell(2, 0) != 1234567.25 ||
        restored->column(1)->textAt(1) != label) {
      qCritical("Project round trip changed table data for %s", qPrintable(suffix));
      return false;
    }
  }

  if (handler.saveproject(directory.filePath("missing/data.aproj"),
                          window.projectFolder())) {
    qCritical("Project save unexpectedly succeeded with a missing parent directory");
    return false;
  }

  QFile corrupted(directory.filePath("truncated.aproj.gz"));
  if (!corrupted.open(QIODevice::WriteOnly) || corrupted.write("bad", 3) != 3)
    return false;
  corrupted.close();
  std::unique_ptr<ApplicationWindow> invalid(handler.openproject(corrupted.fileName()));
  if (invalid) {
    qCritical("A truncated compressed project was accepted");
    return false;
  }
  return true;
}

bool delimitedImport() {
  const QByteArray records = QByteArray::fromHex("efbbbf") +
      QByteArray(u8"Größe;値\r\n1,25;0\r-2,5;bad\n3,75");
  QBuffer input;
  input.setData(records);
  if (!input.open(QIODevice::ReadOnly)) return false;

  AsciiTableImportFilter importer;
  importer.set_separator(";");
  importer.set_convert_to_numeric(true);
  importer.set_numeric_locale(QLocale(QLocale::German));
  std::unique_ptr<AbstractAspect> result(importer.importAspect(input));
  auto *table = qobject_cast<future::Table *>(result.get());
  if (!table || table->rowCount() != 3 || table->columnCount() != 2 ||
      table->column(0)->name() != QString::fromUtf8(u8"Größe") ||
      table->column(1)->name() != QString::fromUtf8(u8"値") ||
      table->column(0)->valueAt(0) != 1.25 || table->column(0)->valueAt(1) != -2.5 ||
      table->column(0)->valueAt(2) != 3.75 || table->column(1)->valueAt(0) != 0.0 ||
      table->column(1)->isInvalid(0) || !table->column(1)->isInvalid(1) ||
      !table->column(1)->isInvalid(2)) {
    qCritical("UTF-8 import changed labels, numeric data or invalid-cell markers");
    return false;
  }
  QBuffer empty;
  if (!empty.open(QIODevice::ReadOnly)) return false;
  std::unique_ptr<AbstractAspect> blank(importer.importAspect(empty));
  auto *blankTable = qobject_cast<future::Table *>(blank.get());
  if (!blankTable || blankTable->columnCount() != 0 || blankTable->rowCount() != 0) {
    qCritical("Empty input unexpectedly created table cells");
    return false;
  }

  QBuffer latin1;
  latin1.setData(QByteArray::fromHex("436166e90a322c35"));
  if (!latin1.open(QIODevice::ReadOnly)) return false;
  std::unique_ptr<AbstractAspect> legacy(importer.importAspect(latin1));
  auto *legacyTable = qobject_cast<future::Table *>(legacy.get());
  if (!legacyTable || legacyTable->columnCount() != 1 || legacyTable->rowCount() != 1 ||
      legacyTable->column(0)->name() != QString::fromUtf8(u8"Café") ||
      legacyTable->column(0)->valueAt(0) != 2.5) {
    qCritical("Latin-1 import changed historical labels or numeric values");
    return false;
  }
  return true;
}

bool plotPdf(ApplicationWindow &window) {
  QTemporaryDir directory;
  if (!directory.isValid()) return false;
  QFile output(directory.filePath("plot.pdf"));
  auto *plot = window.newGraph2D("Regression plot");
  if (!plot) return false;
  static_cast<MyWidget*>(plot)->exportPDF(output.fileName());
  if (!output.open(QIODevice::ReadOnly) || output.read(5) != "%PDF-" ||
      output.size() <= 100) {
    qCritical("Plot export did not create a PDF document");
    return false;
  }
  return true;
}

}  // namespace RegressionChecks
