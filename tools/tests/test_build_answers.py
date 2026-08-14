import pathlib
import sys
import tempfile
import unittest

TOOLS = pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0, str(TOOLS))

from build_answers import load_answers, render_c  # noqa: E402


class BuildAnswersTests(unittest.TestCase):
    def write_source(self, content: bytes) -> pathlib.Path:
        temp = tempfile.NamedTemporaryFile(delete=False)
        temp.write(content)
        temp.close()
        self.addCleanup(pathlib.Path(temp.name).unlink, missing_ok=True)
        return pathlib.Path(temp.name)

    def test_rejects_duplicates(self):
        source = self.write_source("再等一等\n再等一等\n".encode())
        with self.assertRaisesRegex(ValueError, "duplicate"):
            load_answers(source)

    def test_rejects_invalid_utf8(self):
        source = self.write_source(b"valid\n\xff\n")
        with self.assertRaisesRegex(ValueError, "UTF-8"):
            load_answers(source)

    def test_rejects_control_and_overlong_answers(self):
        control = self.write_source("可以\t试试\n".encode())
        with self.assertRaisesRegex(ValueError, "control"):
            load_answers(control)
        overlong = self.write_source(("答" * 37 + "\n").encode())
        with self.assertRaisesRegex(ValueError, "36"):
            load_answers(overlong)

    def test_generates_utf8_c_table_and_glyphs(self):
        source = self.write_source("相信直觉\n会有转机\n".encode())
        answers = load_answers(source)
        header, source_c, glyphs = render_c(answers)
        self.assertIn("#define AB_ANSWER_COUNT 2u", header)
        self.assertIn('"相信直觉"', source_c)
        self.assertEqual(glyphs, "会信有机直相觉转")


if __name__ == "__main__":
    unittest.main()
