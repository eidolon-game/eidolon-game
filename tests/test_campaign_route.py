"""Offline checks for the same generators used by the campaign commandlet."""
import os
from pathlib import Path
import runpy
import shutil
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
import create_authored_campaign_maps as maps


class CampaignRoute(unittest.TestCase):
    def test_generator_order_and_interactive_variants(self):
        maps.check_route(maps.PROJECT, maps.GENERATORS)
        for index, (filename, switch) in enumerate(maps.GENERATORS):
            with self.subTest(index=index):
                namespace = runpy.run_path(str(maps.SCRIPTS / filename))
                maps.check_binding(index, switch, namespace)
                if switch:
                    with self.assertRaisesRegex(ValueError, "interactive switch"):
                        maps.check_binding(index, None, namespace)
                    with self.assertRaisesRegex(ValueError, "gameplay mode"):
                        maps.check_binding(index, switch, {**namespace, "INTERACTIVE_MODE_PATH": namespace["MODE_PATH"]})
                with self.assertRaisesRegex(ValueError, "does not target"):
                    key = "INTERACTIVE_PACKAGE" if switch else "MAP_PACKAGE"
                    maps.check_binding(index, switch, {**namespace, key: "/Game/Eidolon/Maps/Arena"})

    def test_switch_restored_after_generation_fails(self):
        for index in (2, 5):
            filename, key = maps.GENERATORS[index]
            def fail(*args, **kwargs):
                self.assertEqual(os.environ[key], "1")
                raise RuntimeError("generator interrupted")
            with patch.dict(os.environ, {key: "0"}), patch.object(runpy, "run_path", fail):
                previous = sys.path[:]
                with self.assertRaisesRegex(RuntimeError, "interrupted"):
                    maps.run_generator(filename, key)
                self.assertEqual(os.environ[key], "0")
                self.assertEqual(sys.path, previous)

    def test_missing_plan_and_stray_floor(self):
        with self.assertRaisesRegex(ValueError, "route limit"):
            maps.check_route(maps.PROJECT, maps.GENERATORS[:-1])
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            source = Path("Source/Eidolon/World/EidolonCampaignEntry.h")
            (root / source).parent.mkdir(parents=True)
            shutil.copyfile(maps.PROJECT / source, root / source)
            plans = Path("Content/Eidolon/Data/Dungeons")
            shutil.copytree(maps.PROJECT / plans, root / plans)
            floor = root / plans / "abyss_002_authored.json"
            extra = root / plans / "abyss_022_authored.json"
            shutil.copyfile(floor, extra)
            with self.assertRaisesRegex(ValueError, "ordered plan"):
                maps.check_route(root, maps.GENERATORS)
            extra.unlink()
            floor.write_text('{"id":"abyss_003"}')
            with self.assertRaisesRegex(ValueError, "identity"):
                maps.check_route(root, maps.GENERATORS)
            floor.unlink()
            with self.assertRaisesRegex(ValueError, "ordered plan"):
                maps.check_route(root, maps.GENERATORS)


if __name__ == "__main__":
    unittest.main()
