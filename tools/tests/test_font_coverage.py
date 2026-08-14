import re
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[2]


class FontCoverageTests(unittest.TestCase):
    def test_ui_uses_full_gb2312_font(self):
        font_source = ROOT / "components/ui/src/lv_font_cn_16.c"
        self.assertTrue(font_source.is_file(), "full Chinese font source is missing")
        contents = font_source.read_text(encoding="utf-8", errors="ignore")
        self.assertIn("GB2312 一级汉字(3755 字)", contents)
        ui_source = (ROOT / "components/ui/src/ui.c").read_text(encoding="utf-8")
        self.assertIn("LV_FONT_DECLARE(lv_font_cn_16)", ui_source)
        self.assertIn("&lv_font_cn_16", ui_source)

    def test_all_visible_text_is_gb2312_encodable(self):
        sources = [
            ROOT / "assets/source/answers.txt",
            ROOT / "components/ui/src/ui.c",
            ROOT / "components/ui/src/ui_layout.c",
        ]
        quoted = []
        for source in sources:
            text = source.read_text(encoding="utf-8")
            quoted.extend(re.findall(r'"([^"\\]*(?:\\.[^"\\]*)*)"', text))
        visible = "".join(quoted)
        visible.encode("gb2312")


if __name__ == "__main__":
    unittest.main()
