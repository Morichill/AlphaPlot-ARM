"""Audit current Qt catalogs for complete, structurally valid translations."""

import argparse
from collections import Counter
import html.parser
from pathlib import Path
import re
import subprocess
from tempfile import TemporaryDirectory
import xml.etree.ElementTree as ET


ROOT = Path(__file__).resolve().parents[1]
LOCALES = ("ru", "be", "zh", "de", "fr", "ja", "my", "hi")
PLACEHOLDER = re.compile(r"(?<!%)%(?:L?[1-9][0-9]*|L?n)")
INACTIVE = {"obsolete", "vanished"}
RICH_TEXT = re.compile(r"</?[A-Za-z][A-Za-z0-9:-]*(?:\s+[^<>]*)?\s*/?>")


class Structure(html.parser.HTMLParser):
    def __init__(self):
        super().__init__()
        self.tags = []

    def handle_starttag(self, tag, attributes):
        self.tags.append(("start", tag, tuple(attributes)))

    def handle_startendtag(self, tag, attributes):
        self.tags.append(("empty", tag, tuple(attributes)))

    def handle_endtag(self, tag):
        self.tags.append(("end", tag))


def compatible_format(source, translation):
    if Counter(PLACEHOLDER.findall(source)) != Counter(PLACEHOLDER.findall(translation)):
        return False
    if source.count("\n") != translation.count("\n"):
        return False
    if not RICH_TEXT.search(source) and not RICH_TEXT.search(translation):
        return True
    expected = Structure()
    actual = Structure()
    expected.feed(source)
    actual.feed(translation)
    return expected.tags == actual.tags


def messages(path, active_keys=None):
    seen = set()
    for context in ET.parse(path).findall("context"):
        for message in context.findall("message"):
            source = message.findtext("source", "")
            key = context.findtext("name"), source, message.findtext("comment", "")
            translation = message.find("translation")
            if translation is None or translation.get("type") in INACTIVE:
                continue
            if active_keys is not None and key not in active_keys:
                continue
            if key in seen:
                raise ValueError(f"{path.name}: duplicate message {key!r}")
            seen.add(key)
            yield key, message.get("numerus") == "yes", translation


def audit_locale(active, path):
    finished = set()
    drafts = set()
    invalid = set()
    for key, plural, translation in messages(path, active):
        forms = [form.text or "" for form in translation.findall("numerusform")]
        if plural != active[key] or plural != bool(forms):
            invalid.add(key)
            continue
        if not forms:
            forms = [translation.text or ""]
        if not all(form.strip() for form in forms):
            continue
        if any(not compatible_format(key[1], form) for form in forms):
            invalid.add(key)
        elif translation.get("type") == "unfinished":
            drafts.add(key)
        else:
            finished.add(key)
    return finished, drafts, invalid


def audit(source, require_complete, show_missing):
    active = {key: plural for key, plural, _ in messages(source)}
    if not active:
        raise ValueError("lupdate extracted no source messages")
    print(f"en: {len(active)}/{len(active)} extracted source messages")
    success = True
    for code in LOCALES:
        path = ROOT / "data" / "translations" / f"alphaplot_{code}.ts"
        finished, drafts, invalid = audit_locale(active, path)
        missing = active.keys() - finished - drafts - invalid
        print(f"{code}: {len(finished)}/{len(active)} complete, "
              f"{len(drafts)} drafts, {len(missing)} missing, {len(invalid)} format errors")
        if show_missing:
            for label, entries in (("missing", missing), ("draft", drafts), ("invalid", invalid)):
                for context, source_text, _ in sorted(entries):
                    print(f"  {label} {context}: {source_text!r}")
        success &= bool(finished or drafts) and not invalid
        if require_complete:
            success &= len(finished) == len(active)
    return success


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--lupdate", default="lupdate")
    parser.add_argument("--require-complete", action="store_true")
    parser.add_argument("--show-missing", action="store_true")
    args = parser.parse_args()
    with TemporaryDirectory(prefix="alphaplot-i18n-") as directory:
        source = Path(directory) / "alphaplot_en.ts"
        subprocess.run(
            [args.lupdate, "-no-obsolete", "-locations", "none",
             str(ROOT / "alphaplot" / "src"), "-extensions", "cpp,h,ui",
             "-ts", str(source)],
            check=True,
        )
        return 0 if audit(source, args.require_complete, args.show_missing) else 1


if __name__ == "__main__":
    raise SystemExit(main())
