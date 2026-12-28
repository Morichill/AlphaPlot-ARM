"""Run native AlphaPlot integration checks and write a JUnit report."""

import argparse
from dataclasses import dataclass
import os
from pathlib import Path
import subprocess
import sys
import time
import xml.etree.ElementTree as ET


LANGUAGES = ("en", "ru", "be", "zh", "de", "fr", "ja", "my", "hi")


@dataclass(frozen=True)
class Case:
    name: str
    arguments: tuple[str, ...]
    exit_code: int = 0
    expected_output: str = ""


def cases(arch, graphics):
    run = f"--smoke-test={arch}"
    yield Case("project-round-trip", (run, "--check-project"))
    yield Case("delimited-import", (run, "--check-import"))
    yield Case("export-pdf", (run, "--check-pdf"))
    for language in LANGUAGES:
        yield Case(f"interface-{language}", (run, f"--lang={language}"))
    wrong_arch = "arm64" if arch == "x86_64" else "x86_64"
    yield Case(
        "reject-wrong-architecture",
        (f"--smoke-test={wrong_arch}",),
        exit_code=1,
        expected_output=f"Expected {wrong_arch}, built {arch}",
    )
    if graphics:
        yield Case("opengl-surface", (run, "--check-3d"))


def run_case(executable, case, platform, case_element):
    environment = os.environ.copy()
    if platform:
        environment["QT_QPA_PLATFORM"] = platform
    started = time.monotonic()
    failure = None
    output = ""
    try:
        process = subprocess.run(
            [str(executable), *case.arguments],
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
            encoding="utf-8",
            errors="replace",
            timeout=45,
            env=environment,
            check=False,
        )
        output = process.stdout
        if process.returncode != case.exit_code:
            failure = f"Expected exit {case.exit_code}, got {process.returncode}"
        elif case.expected_output and case.expected_output not in output:
            failure = f"Missing expected output {case.expected_output!r}"
    except subprocess.TimeoutExpired as error:
        failure = "Process exceeded 45 seconds"
        output = (error.output or b"").decode("utf-8", errors="replace")
    except OSError as error:
        failure = str(error)

    case_element.set("time", f"{time.monotonic() - started:.3f}")
    ET.SubElement(case_element, "system-out").text = "".join(
        character for character in output if character in "\n\r\t" or ord(character) >= 32
    )
    if failure:
        ET.SubElement(case_element, "failure", message=failure).text = failure
        print(f"FAIL {case.name}: {failure}\n{output}", flush=True)
        return False

    print(f"PASS {case.name}", flush=True)
    return True


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", type=Path)
    parser.add_argument("--arch", choices=("x86_64", "arm64"), required=True)
    parser.add_argument("--platform", choices=("offscreen", "xcb", "cocoa", "windows"))
    parser.add_argument("--graphics", action="store_true")
    parser.add_argument("--junit", type=Path, required=True)
    args = parser.parse_args()
    executable = args.executable.resolve(strict=True)
    failed = 0
    suite = ET.Element("testsuite", name="AlphaPlot native integration")
    for case in cases(args.arch, args.graphics):
        case_element = ET.SubElement(suite, "testcase", name=case.name, classname=args.arch)
        if not run_case(executable, case, args.platform, case_element):
            failed += 1
    suite.set("tests", str(len(suite)))
    suite.set("failures", str(failed))
    args.junit.parent.mkdir(parents=True, exist_ok=True)
    ET.ElementTree(suite).write(args.junit, encoding="utf-8", xml_declaration=True)
    return int(bool(failed))


if __name__ == "__main__":
    sys.exit(main())
