"""Offline regression checks for the packaged First Descent inputs."""
from itertools import permutations, product
import json
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "scripts"))
import create_authored_campaign_maps as maps
import create_valdris_prologue as surface
import first_descent_art as art
from import_mine_borer import convert_bounds, resolve_axes


class Descent(unittest.TestCase):
    def test_both_assemblies(self):
        manifest = art.verify()
        for names in (art.CITY, ("Catacombs","Grate","Crawler")):
            bounds = {n: [manifest["meshes"][n]["bounds_cm"][side] for side in ("min","max")] for n in names}
            for perm in permutations((1,2,3)):
                for signs in product((-1,1), repeat=3):
                    axes = tuple(a*s for a,s in zip(perm,signs))
                    rotation = art.alignment(axes)
                    self.assertEqual(art.basis(*rotation), axes)
                    inverse = tuple(next(i if v > 0 else -i for i,v in enumerate(axes,1)
                                         if abs(v) == index) for index in (1,2,3))
                    for scale in (.01,1,100):
                        observed = {n: convert_bounds(b, inverse, 1/scale) for n,b in bounds.items()}
                        self.assertEqual(resolve_axes(bounds, observed), (axes,scale))
        with self.assertRaises(RuntimeError):
            resolve_axes({"cube": ([-1]*3,[1]*3)}, {"cube": ([-1]*3,[1]*3)})

    def test_bad_bundle(self):
        info = art.verify()
        with tempfile.TemporaryDirectory() as tmp:
            directory = Path(tmp)
            for f in art.SOURCE.iterdir():
                if f.name != "manifest.json":
                    (directory / f.name).write_bytes(f.read_bytes())
            for key, name, prop, wrong in (("meshes","Grate","file","../wrong.glb"),
                                            ("meshes","Toy","mapped",0),
                                            ("meshes","Crawler","triangles",1),
                                            ("sounds","Family","sha256","bad")):
                with self.subTest(asset=name), patch.dict(info[key][name], {prop:wrong}):
                    (directory/"manifest.json").write_text(json.dumps(info))
                    with self.assertRaises(ValueError):
                        art.verify(directory)
            (directory/"manifest.json").write_text(json.dumps(info))
            (directory/info["meshes"]["Veyr"]["file"]).write_bytes(b"bad")
            with self.assertRaisesRegex(ValueError, "Veyr checksum"):
                art.verify(directory)

    def test_cook_list_fails_closed(self):
        with tempfile.TemporaryDirectory() as tmp, patch.object(maps, "PROJECT", Path(tmp)):
            folder = Path(tmp) / "Content/Eidolon/Maps"
            folder.mkdir(parents=True)
            out = Path(tmp) / "Saved/EidolonAuthoredMaps.json"
            expected = ["ValdrisPrologue"]+[f"AbyssFloor{i:03d}" for i in range(1,len(maps.GENERATORS))]
            for name in expected:
                if name != "AbyssFloor001":
                    (folder/(name+".umap")).write_bytes(b"fixture")
            floor = folder/"AbyssFloor001.umap"
            for missing in (True,False):
                if not missing:
                    floor.touch()
                with self.assertRaisesRegex(RuntimeError, "AbyssFloor001"):
                    maps.write_package_manifest()
                self.assertFalse(out.exists())
            floor.write_bytes(b"fixture")
            maps.write_package_manifest()
            result = json.loads(out.read_bytes())
            self.assertEqual(result["maps"], ["/Game/Eidolon/Maps/"+name for name in expected])
            self.assertEqual(result["startup_map"], surface.MAP_PACKAGE)

    def test_farewell(self):
        chapters = json.loads((ROOT/"Content/Eidolon/Data/campaign.json").read_bytes())["chapters"]
        lines = chapters[0]["dialogue"]
        for key in ("speaker","speaker_en"):
            self.assertEqual([line[key] for line in lines], ["Darius","Elara","Lyra"])
        for chapter in chapters[:2]:
            self.assertNotIn("noah", json.dumps(chapter).lower())
        surface.validate()
        with patch.dict(surface.VOLUMES, {"bench": (surface.START,(100,60,55))}):
            with self.assertRaisesRegex(ValueError,"intersects bench"):
                surface.validate()


if __name__ == "__main__":
    unittest.main()
