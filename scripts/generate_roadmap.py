"""Generate the AlphaPlot engineering and validation roadmap as a UTF-8 CSV."""

import argparse
import csv
from itertools import product
from pathlib import Path


WORKFLOWS = [
    ("CSV import", "Import a header and typed columns", "compare parsed cells, order and missingness against the input manifest"),
    ("Text import", "Detect encoding and delimiters in text data", "compare Unicode fields and delimiter error positions with the fixture"),
    ("Spreadsheet import", "Preview and import selected sheets and ranges", "compare range bounds, cell types and displayed formulas"),
    ("Live input", "Resume streaming after a disconnect", "check ordering, dropped-sample counters and bounded buffering"),
    ("Table editing", "Edit cells, columns and labels through undo and redo", "compare snapshots before editing, after editing and after redo"),
    ("Derived columns", "Recompute formula columns after a dependency changes", "compare derived values with reference values and report cycles"),
    ("Data cleanup", "Filter, sort and mark invalid observations", "compare row identifiers, masks and stable sort order"),
    ("Descriptive statistics", "Calculate grouped statistics and missing-value counts", "compare summary values and counts with a reference"),
    ("Hypothesis tests", "Run inference with documented test assumptions", "compare test statistic, degrees of freedom and p-value with a reference"),
    ("Linear regression", "Fit a linear model and export residuals", "compare coefficients, intervals and residuals with a reference"),
    ("Nonlinear fitting", "Fit a model with bounds and starting values", "compare parameters and convergence status with reference runs"),
    ("Peak fitting", "Separate overlapping peaks and display confidence intervals", "check fitted positions, amplitudes and uncertainty"),
    ("Fourier analysis", "Transform a uniformly sampled signal", "check dominant frequency, window convention and amplitude scale"),
    ("Interpolation", "Interpolate values on a specified output grid", "compare endpoints, extrapolation behavior and pointwise values"),
    ("Signal filtering", "Suppress noise and preserve the useful frequency band", "check attenuation, phase behavior and boundary samples"),
    ("Interactive 2D", "Pan, zoom and inspect points on a 2D plot", "check visible bounds, point identity and redraw latency"),
    ("Plot layout", "Align and label several panels with shared scales", "check axis synchronization, labels and panel bounds"),
    ("3D surface", "Render and rotate a gridded surface", "check mesh extent, missing cells and software or hardware rendering behavior"),
    ("Heat map", "Apply a documented color normalization to a matrix", "compare bin values, color scale endpoints and missing-color handling"),
    ("Publication export", "Export a plot to SVG, PDF and PNG", "check dimensions, clipping, fonts and accessibility of labels"),
    ("Project recovery", "Recover the last consistent project after process termination", "check referenced data, revision and recovery message"),
    ("Legacy projects", "Open, save and reopen a project from a previous format", "compare project objects, data, settings and supported plot properties"),
    ("Reusable templates", "Apply a reusable plot and analysis template", "compare styles, parametrization and source data bindings"),
    ("Batch workflow", "Run the same processing steps on several inputs", "compare reports, exit codes and traceable input identifiers"),
    ("Localization", "Complete a project workflow after switching language", "check persisted locale, fonts, number parsing and translated control captions"),
]

TARGETS = [
    "Windows 11 x86-64",
    "Windows 11 ARM64",
    "Linux x86-64",
    "Linux ARM64",
    "macOS Intel x86-64",
    "macOS Apple Silicon ARM64",
]

FIXTURES = [
    ("reference", "a small documented reference project with independently computed results", "the reference result matches within its declared tolerance"),
    ("empty", "an empty source or selection with valid metadata", "the workflow returns a documented empty result or validation error"),
    ("single", "the smallest valid or nearly valid input with one observation", "minimum-size requirements and boundary behavior are explicit"),
    ("missing", "internal gaps, blank fields and an all-missing group", "missing observations follow the documented policy"),
    ("duplicates", "repeated labels, coordinates or observations in known positions", "identity, order and collision behavior are preserved as specified"),
    ("numeric-limits", "very small and large values, NaN and infinities where the format supports them", "valid values stay finite where required and invalid values are reported"),
    ("regional", "comma decimals and localized dates with an explicit input locale", "numeric and date values agree with the reference locale interpretation"),
    ("unicode", "Cyrillic, Han, Japanese, Burmese and Devanagari labels and paths", "text survives save, reopening and export without corruption"),
    ("irregular", "unsorted data, uneven intervals and mixed column types", "input is either handled correctly or rejected with an actionable diagnostic"),
    ("large", "a representative large dataset scaled to the capability under test", "peak memory, latency and output accuracy meet the recorded budget"),
]

PHASES = [
    ("Define acceptance", "Record the expected outcome, units, tolerances and applicability for {case}.", "An independent oracle or explicit manual criterion is recorded."),
    ("Build fixture", "Create a versioned fixture using {case}.", "The fixture and its expected properties can be regenerated."),
    ("Run baseline", "Run the current AlphaPlot build with {fixture} and capture the outcome.", "The build ID, settings, driver and outcome are traceable."),
    ("Compare reference", "Run the workflow with {fixture} and {oracle}.", "The result agrees with the reference or produces a documented discrepancy."),
    ("Cover errors", "Interrupt the workflow or feed an invalid equivalent of {fixture}, as applicable.", "The application exits cleanly from the operation and existing project state remains readable."),
    ("Verify persistence", "Save and reopen the project and any supported output after running {fixture}.", "The workflow's persisted objects and data match the documented round-trip contract."),
    ("Measure", "Repeat the {fixture} run with warm and cold application state and record duration and peak memory.", "The baseline includes repeat counts, variability and environment metadata."),
    ("Optimize", "Profile the slowest stage reached by {fixture} and apply a measured improvement when outside budget.", "Measurements quantify any change and the output still passes the reference check."),
    ("Automate", "Add the repeatable {fixture} check to the relevant test suite or record its manual procedure.", "A future build can reproduce the check and report its outcome."),
    ("Release gate", "Run the acceptance checks for {fixture} against the release candidate.", "{acceptance} and any deviations are tracked with evidence."),
]


def write_roadmap(destination):
    with destination.open("w", encoding="utf-8-sig", newline="") as output:
        writer = csv.writer(output)
        writer.writerow(("step", "area", "target", "fixture", "phase", "workflow", "action", "pass_criterion"))
        combinations = product(WORKFLOWS, FIXTURES, TARGETS, PHASES)
        for index, (workflow, fixture, target, phase) in enumerate(combinations, 1):
            area, description, oracle = workflow
            fixture_name, case, acceptance = fixture
            phase_name, action, criterion = phase
            parameters = dict(fixture=fixture_name, case=case, oracle=oracle, acceptance=acceptance.capitalize())
            writer.writerow(
                (index, area, target, fixture_name, phase_name, description,
                 action.format(**parameters), criterion.format(**parameters))
            )
    return index


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("destination", type=Path)
    args = parser.parse_args()
    args.destination.parent.mkdir(parents=True, exist_ok=True)
    count = write_roadmap(args.destination)
    print(f"{count:,} steps written to {args.destination}")


if __name__ == "__main__":
    main()
