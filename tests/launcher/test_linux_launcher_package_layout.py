"""Keep generated Linux support files readable by installed legacy updaters."""
import hashlib
import importlib.util
import json
from pathlib import Path
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[2]
spec = importlib.util.spec_from_file_location('linux_package', ROOT / 'tools/build/build-linux-launcher.py')
build = importlib.util.module_from_spec(spec)
spec.loader.exec_module(build)


class LinuxGuideLayoutTests(unittest.TestCase):
    def test_fresh_and_reused_package_keep_legacy_compatible_paths(self):
        with tempfile.TemporaryDirectory() as directory:
            package = Path(directory)
            build.stage_deck_guide(package)
            guide = package / 'Support/Launcher/Licenses/SteamDeck-Guide.txt'
            self.assertEqual(guide.read_bytes(), (ROOT / 'docs/players/steam-deck-launcher.md').read_bytes())
            old = package / 'Support/Launcher/SteamDeck.txt'
            old.write_bytes(b'previous published guide')
            manifest = old.with_name('manifest.json')
            manifest.write_text(json.dumps({'files': {
                'Support/Launcher/SteamDeck.txt': hashlib.sha256(old.read_bytes()).hexdigest()
            }}), encoding='utf-8')
            build.stage_deck_guide(package)
            self.assertFalse(old.exists())
            self.assertTrue(guide.is_file())

    def test_modified_or_unowned_previous_guide_is_preserved(self):
        with tempfile.TemporaryDirectory() as directory:
            package = Path(directory)
            old = package / 'Support/Launcher/SteamDeck.txt'
            old.parent.mkdir(parents=True)
            old.write_bytes(b'keep local changes')
            for files in ({}, {'Support/Launcher/SteamDeck.txt': '0' * 64}):
                old.with_name('manifest.json').write_text(json.dumps({'files': files}), encoding='utf-8')
                with self.assertRaisesRegex(SystemExit, 'unowned or modified'):
                    build.stage_deck_guide(package)
                self.assertEqual(old.read_bytes(), b'keep local changes')


if __name__ == '__main__':
    unittest.main()
