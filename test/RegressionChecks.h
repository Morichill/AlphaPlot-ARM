#pragma once

class ApplicationWindow;

namespace RegressionChecks {
bool projectRoundTrip(ApplicationWindow &window);
bool delimitedImport();
bool plotPdf(ApplicationWindow &window);
}  // namespace RegressionChecks
