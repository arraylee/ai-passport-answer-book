import subprocess
import tempfile
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[2]


class UiApiTests(unittest.TestCase):
    def test_render_uses_session_answer_index_without_runtime_text(self):
        source = """
            #include "answer_book/ui.h"

            void render_answer(ab_session_view_t view) {
                ab_ui_render(view, 500u, 1234u);
            }
        """
        with tempfile.TemporaryDirectory() as temp_dir:
            check = Path(temp_dir) / "ui_api_check.c"
            check.write_text(source, encoding="utf-8")
            result = subprocess.run(
                [
                    "cc",
                    "-std=c11",
                    "-fsyntax-only",
                    "-I",
                    str(ROOT / "components/ui/include"),
                    "-I",
                    str(ROOT / "components/core/include"),
                    str(check),
                ],
                capture_output=True,
                text=True,
                check=False,
            )
        self.assertEqual(result.returncode, 0, result.stderr)


if __name__ == "__main__":
    unittest.main()
