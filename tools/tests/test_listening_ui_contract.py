import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[2]


class ListeningUiContractTests(unittest.TestCase):
    def test_listening_uses_dynamic_microphone_without_progress_widgets(self):
        source = (ROOT / "components/ui/src/ui.c").read_text(encoding="utf-8")
        self.assertNotIn("progress_track", source)
        self.assertNotIn("progress_fill", source)
        self.assertNotIn("meter[", source)
        self.assertIn("ab_ui_mic_effect", source)
        self.assertIn("mic_halo_outer", source)
        self.assertIn("mic_core", source)


if __name__ == "__main__":
    unittest.main()
