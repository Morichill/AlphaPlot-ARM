import sys
import tempfile
import unittest
from pathlib import Path


sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from check_translations import audit_locale, compatible_format, messages


class CatalogTests(unittest.TestCase):
    def test_format_accepts_reordered_arguments(self):
        self.assertTrue(compatible_format("<b>%1</b> → %2\n", "<b>%1</b> ← %2\n"))
        self.assertTrue(compatible_format("%1 to %2", "%2 à partir de %1"))
        self.assertTrue(compatible_format("%% text %L1", "%% texte %L1"))

    def test_format_rejects_lost_parameters_and_markup(self):
        self.assertFalse(compatible_format("value %1", "valeur"))
        self.assertFalse(compatible_format("%1 and %1", "%1"))
        self.assertFalse(compatible_format("a\nb", "a b"))
        self.assertFalse(compatible_format('<a href="x">Open</a>', '<a href="y">Ouvrir</a>'))
        self.assertFalse(compatible_format("<b>Open</b>", "<i>Ouvrir</i>"))

    def test_draft_does_not_count_as_finished_and_duplicate_is_rejected(self):
        key = ("UI", "Open", "")
        source = ("<TS><context><name>UI</name>"
                  "<message><source>Open</source><translation type='unfinished'>"
                  "Ouvrir</translation></message></context></TS>")
        with tempfile.TemporaryDirectory() as directory:
            file = Path(directory) / "fr.ts"
            file.write_text(source, encoding="utf-8")
            self.assertEqual(audit_locale({key: False}, file), (set(), {key}, set()))
            file.write_text(source.replace("</context>", source[source.index("<message>"):source.index("</context>")] + "</context>"),
                            encoding="utf-8")
            with self.assertRaisesRegex(ValueError, "duplicate message"):
                list(messages(file))


if __name__ == "__main__":
    unittest.main()
