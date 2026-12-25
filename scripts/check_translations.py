"""Report finished, placeholder-compatible Qt interface translations."""

import argparse
from collections import Counter
from pathlib import Path
import re
import subprocess
from tempfile import TemporaryDirectory
import xml.etree.ElementTree as ET


ROOT = Path(__file__).resolve().parents[1]
LOCALES = ("ru", "be", "zh", "de", "fr", "ja", "my", "hi")
PLACEHOLDER = re.compile(r"%(?:L?[1-9][0-9]*|L?n)")
INACTIVE = {"obsolete", "vanished"}


def messages(path):
    for context in ET.parse(path).findall("context"):
        for message in context.findall("message"):
            source = message.findtext("source", "")
            key = context.findtext("name"), source, message.findtext("comment", "")
            translation = message.find("translation")
            if translation is not None and translation.get("type") not in INACTIVE:
                yield key, translation


def audit(source, require_complete):
    active = dict(messages(source))
    print(f"en: {len(active)}/{len(active)} extracted source messages")
    successful = True
    for code in LOCALES:
        path = ROOT / "data" / "translations" / f"alphaplot_{code}.ts"
        finished = 0
        drafts = 0
        mismatches = []
        for key, translation in messages(path):
            if key not in active:
                continue
            forms = [form.text or "" for form in translation.findall("numerusform")]
            if not forms:
                forms = [translation.text or ""]
            if not all(form.strip() for form in forms):
                continue
            expected = Counter(PLACEHOLDER.findall(key[1]))
            if any(Counter(PLACEHOLDER.findall(form)) != expected for form in forms):
                mismatches.append(key)
                continue
            if translation.get("type") == "unfinished":
                drafts += 1
            else:
                finished += 1

        available = finished + drafts
        percentage = available / len(active) if active else 0
        print(f"{code}: {available}/{len(active)} ({percentage:.1%}), "
              f"{drafts} of these marked unfinished, "
              f"{len(mismatches)} placeholder mismatches")
        for context, source_text, _ in mismatches:
            print(f"  {context}: {source_text!r}")
        successful &= available > 0 and (not require_complete or finished == len(active))
    return successful


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--lupdate", default="lupdate")
    parser.add_argument("--require-complete", action="store_true")
    args = parser.parse_args()
    with TemporaryDirectory(prefix="alphaplot-i18n-") as directory:
        source = Path(directory) / "alphaplot_en.ts"
        subprocess.run(
            [args.lupdate, "-no-obsolete", "-locations", "none",
             str(ROOT / "alphaplot" / "src"), "-extensions", "cpp,h,ui",
             "-ts", str(source)],
            check=True,
        )
        return 0 if audit(source, args.require_complete) else 1


if __name__ == "__main__":
    raise SystemExit(main())
