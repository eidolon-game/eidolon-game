"""Fail closed on silent downgrades of the optional UE skeletal benchmark."""
import copy
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"scripts"))
import first_descent_rig as module


class RigCases(unittest.TestCase):
    def test_delivery(self):
        report = module.verify_rig()
        self.assertEqual(len(report["joints"]),22)
        self.assertLess(report["max_joint_drift_mm"],.5)
        self.assertLess(report["foot_slide_mm"],.1)

    def test_provenance(self):
        with tempfile.TemporaryDirectory() as temp:
            work=Path(temp)
            (work/"rig.json").write_bytes((module.SOURCE/"rig.json").read_bytes())
            (work/"SK_CrawlerStrike.glb").write_bytes(b"truncated")
            with self.assertRaisesRegex(ValueError,"provenance"):
                module.verify_rig(work)

    def test_corrupt_import_contracts(self):
        file=module.SOURCE/"SK_CrawlerStrike.glb"
        doc=module.glb_document(file.read_bytes(),file)
        def remove_tangent(d):
            item=next(p for p in d["meshes"][0]["primitives"] if
                      "normalTexture" in d["materials"][p["material"]])
            del item["attributes"]["TANGENT"]
        def bad_start(d):
            sampler=d["animations"][0]["samplers"][0]
            d["accessors"][sampler["input"]]["min"] = [1/60]
        for mutate in (remove_tangent,bad_start,lambda d:d["skins"][0]["joints"].pop(),
                       lambda d:d["animations"][0]["channels"].clear(),
                       lambda d:d["meshes"][0]["primitives"][0]["attributes"].pop("WEIGHTS_0")):
            copy_doc=copy.deepcopy(doc)
            mutate(copy_doc)
            with self.subTest(mutate=mutate),patch.object(module,"glb_document",return_value=copy_doc):
                with self.assertRaises(ValueError):
                    module.verify_rig()
