"""Contract tests using ordinary Python. No map files or engine installation required."""
from copy import deepcopy
import json
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory
from types import SimpleNamespace
import unittest
from unittest.mock import Mock, patch

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "scripts"))
import audit_route_chapters_ue as audit
import route_authoring as authoring
from route_authoring import rooms


class Actor:
    def __init__(self, name, location):
        self.name, self.location = name, list(location)
        self.props = {"tags": [name], "is_editor_only_actor": False}

    def get_path_name(self):
        return self.name

    def get_class(self):
        return SimpleNamespace(get_path_name=lambda: "/Script/Engine.TextRenderActor")

    def set_editor_property(self, name, value):
        self.props[name] = value

    def get_editor_property(self, name):
        return self.props[name]


class TargetPoint(Actor):
    pass


def generated():
    """Record actual rooms.build calls. Do not populate the mock from the plan."""
    worlds = {}
    editor, sign = Mock(), Mock()
    ue = SimpleNamespace(Name=str, Actor=Actor, TargetPoint=TargetPoint, WorldSettings=object(),
                         PlayerStart=object(), TextRenderActor=object(), TextRenderComponent=object(),
                         Rotator=lambda yaw: yaw)
    targets = rooms.read_anchors()

    def spawn(kind, name, location):
        if kind is not TargetPoint:
            return sign
        marker = TargetPoint(name, location)
        world.actors.append(marker)
        return marker

    for i, name in enumerate(rooms.CHAPTERS):
        package = rooms.MAP_FOLDER + "/" + name
        world = SimpleNamespace(get_path_name=lambda p=package: p + "." + p.split("/")[-1], actors=[])
        with patch.object(rooms, "create_graybox", return_value=(editor, world, spawn, Mock())) as build, \
                patch.object(rooms, "light"), patch.object(rooms, "build_shell"):
            rooms.build(ue, i, name, targets)
            build.assert_called_once_with(ue, package, rooms.MODE)
        worlds[name] = world

    mode = SimpleNamespace(get_path_name=lambda: rooms.MODE)
    ue.EditorLoadingAndSavingUtils = SimpleNamespace(load_map=lambda path: worlds[Path(path).stem])
    ue.GameplayStatics = SimpleNamespace(
        get_actor_of_class=lambda world, kind: SimpleNamespace(get_editor_property=lambda prop: mode),
        get_all_actors_of_class=lambda world, kind: [a for a in world.actors if isinstance(a, kind)])
    return ue, worlds


class AuthoringTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.source = authoring.source_inventory()
        cls.plan = authoring.project(cls.source)

    def test_dry_run_command_and_second_pass(self):
        command = [sys.executable, "-B", str(ROOT / "scripts/route_authoring.py")]
        with TemporaryDirectory() as tmp:
            first = subprocess.check_output(command + ["--dry-run", "--json"], cwd=tmp)
            self.assertEqual(list(Path(tmp).iterdir()), [])
            self.assertEqual(json.loads(first), self.plan)
            plan = Path(tmp) / "plan.json"
            plan.write_bytes(first)
            for args in (["--check", str(plan)], ["--dry-run", "--inventory", str(plan)]):
                second = subprocess.check_output(command + args + ["--json"], cwd=tmp)
                self.assertEqual(first, second)
            invalid = json.loads(first)
            invalid["chapters"][-1]["actors"][5]["tags"].remove("route_target_origin")
            plan.write_text(json.dumps(invalid))
            failed = subprocess.run(command + ["--check", str(plan), "--json"], cwd=tmp, capture_output=True)
            self.assertNotEqual(failed.returncode, 0)
            self.assertFalse(failed.stdout)
            self.assertIn(b"CampaignChapter26/route_5", failed.stderr)

    def test_scope_and_character_roles(self):
        rows = self.plan["chapters"]
        self.assertEqual([r["package"] for r in rows],
                         [f"/Game/Eidolon/Maps/CampaignChapter{n:02d}" for n in range(4, 27)])
        self.assertEqual(len({a for row in rows for a in row["actions"]}), 100)
        self.assertEqual(sum(len(row["actions"]) for row in rows), 232)
        self.assertEqual(sum(len({a["role"] for a in row["actions"].values()}) for row in rows), 165)
        for chapter, action, tag, role in [(17, "route_dialogue_17_0", "route_1", "riven"),
                                           (17, "route_dialogue_17_1", "route_3", "selene"),
                                           (26, "route_dialogue_26_0", "route_3", "aurelion"),
                                           (26, "route_dialogue_26_1", "route_3", "aurelion"),
                                           (26, "route_aurelion", "route_0", "final_battle")]:
            self.assertEqual(rows[chapter - 4]["actions"][action], {"station": tag, "role": "route_target_" + role})
        for ending in ("custodian", "origin", "guild", "freedom"):
            self.assertEqual(rows[-1]["actions"][ending], {"station": "route_5", "role": "route_target_origin"})

    def test_preserve_unrelated_data(self):
        source = deepcopy(self.source)
        marker = source["chapters"][13]["actors"][1]
        marker.update(id="renamed_by_artist", metadata={"art": 1})
        marker["tags"].append("lighting_review")
        before = deepcopy(source)
        plan = authoring.project(source)
        self.assertEqual(source, before)
        after = plan["chapters"][13]["actors"][1]
        self.assertEqual(after["tags"], ["route_1", "lighting_review", "route_target_riven"])
        self.assertEqual(after["metadata"], marker["metadata"])
        self.assertEqual(after["id"], marker["id"])
        self.assertEqual(authoring.project(plan), plan)

    def test_missing_duplicate_incompatible_or_relocated(self):
        for fault in ("missing_station", "missing_role", "duplicate_actor", "duplicate_local",
                      "wrong_class", "editor_only", "misplaced", "stale_action", "missing_actor"):
            with self.subTest(fault=fault):
                plan = deepcopy(self.plan)
                row = plan["chapters"][13]
                actors = row["actors"]
                riven, selene = actors[1], actors[3]
                if fault == "missing_station":
                    riven["tags"].remove("route_1")
                elif fault == "missing_role":
                    riven["tags"].remove("route_target_riven")
                elif fault == "duplicate_actor":
                    actors.append(dict(riven, id="other"))
                elif fault == "duplicate_local":
                    selene["tags"].append("ROUTE_TARGET_SELENE")
                elif fault == "wrong_class":
                    riven["class"] = "/Script/Engine.TextRenderActor"
                elif fault == "editor_only":
                    riven["editor_only"] = True
                elif fault == "misplaced":
                    riven["tags"][1], selene["tags"][1] = selene["tags"][1], riven["tags"][1]
                elif fault == "stale_action":
                    row["actions"]["route_dialogue_17_0"]["station"] = "route_5"
                else:
                    actors.pop(1)
                with self.assertRaisesRegex(ValueError, "CampaignChapter17"):
                    authoring.project(plan, strict=True)

    def test_invalid_raw_sources_and_scope(self):
        for fault in ("untagged", "partial", "spawn_alias", "wrong_package", "duplicate_chapter",
                      "truncated", "wrong_mode", "incompatible"):
            with self.subTest(fault=fault):
                source = deepcopy(self.source)
                rows = source["chapters"]
                scene = rows[-1]
                actor = scene["actors"][3]
                if fault == "untagged":
                    actor["tags"] = []
                elif fault == "partial":
                    actor["tags"].append("route_target_aurelion")
                elif fault == "spawn_alias":
                    actor["tags"].append("route_spawn")
                elif fault == "wrong_package":
                    scene["package"] = "/Game/Eidolon/Maps/ValdrisPrologue"
                elif fault == "duplicate_chapter":
                    rows[-1] = rows[-2]
                elif fault == "truncated":
                    rows.pop()
                elif fault == "wrong_mode":
                    scene["game_mode"] = "Arena"
                else:
                    actor["class"] = "StaticMeshActor"
                with self.assertRaises(ValueError):
                    authoring.project(source)
        with self.assertRaises(ValueError):
            authoring.project(self.source, strict=True)
        with self.assertRaisesRegex(ValueError, "Duplicate JSON key"):
            json.loads('{"schema":1,"schema":1}', object_pairs_hook=authoring.unique_keys)

    def test_source_drift(self):
        original = rooms.ANCHORS.read_text()
        for changed in [original.replace("route_call_riven, 1, riven", "route_call_riven, 3, selene"),
                        original.replace("route_dialogue_26_0, 3, aurelion", "route_dialogue_26_0, 5, origin"),
                        original.replace("EIDOLON_ROUTE_ANCHOR(26, freedom, 5, origin)", "")]:
            with patch.object(rooms, "ANCHORS") as table:
                table.read_text.return_value = changed
                with self.assertRaises(ValueError):
                    authoring.contract()
        with patch.object(rooms, "station_tags", return_value=[]), self.assertRaisesRegex(ValueError, "disagree"):
            authoring.project(self.source)

    def test_actual_generator_and_read_only_inspector(self):
        ue, worlds = generated()
        paths = {package: Path(name + ".umap") for package, name in authoring.packages().items()}
        with patch.object(audit, "inputs", return_value=paths):
            self.assertEqual(audit.audit(ue, ROOT), [authoring.describe(row) for row in self.plan["chapters"]])
            for row in self.plan["chapters"]:
                world = worlds[row["package"].split("/")[-1]]
                actual = {a.name: (a.location, a.props["tags"]) for a in world.actors}
                self.assertEqual(actual, {a["id"]: (a["location_cm"], a["tags"]) for a in row["actors"]})
            world = worlds["CampaignChapter17"]
            sign = Actor("route_1_sign_0", (0, 0, 0))
            world.actors.append(sign)
            sign.props["tags"].append("ROUTE_TARGET_RIVEN")
            with self.assertRaisesRegex(ValueError, "duplicate tag"):
                audit.audit(ue, ROOT)
            sign.props["tags"] = ["route_target_unknown"]
            with self.assertRaisesRegex(ValueError, "incompatible actor"):
                audit.audit(ue, ROOT)
            world.actors.pop()
            for marker in world.actors:
                marker.props["tags"] = [marker.name]
            with self.assertRaisesRegex(ValueError, "missing roles"):
                audit.audit(ue, ROOT)
            self.assertTrue(all(m.props["tags"] == [m.name] for m in world.actors))

    def test_preflight_and_loaded_world(self):
        names = list(authoring.packages())
        for bad in (names[:-1], names + [names[-1]], [*names, names[-1].lower()]):
            with patch.object(Path, "read_text", return_value=json.dumps({"maps": bad})):
                with self.assertRaisesRegex(ValueError, "exactly once"):
                    audit.inputs(ROOT)
        payload = json.dumps({"maps": ["/Game/Eidolon/Maps/ValdrisPrologue", *names]})
        with patch.object(Path, "read_text", return_value=payload):
            with patch.object(Path, "is_file", return_value=False), self.assertRaisesRegex(ValueError, "Missing or empty"):
                audit.inputs(ROOT)
            with patch.object(Path, "is_file", return_value=True), patch.object(Path, "stat") as stat:
                stat.return_value.st_size = 0
                with self.assertRaisesRegex(ValueError, "Missing or empty"):
                    audit.inputs(ROOT)
                stat.return_value.st_size = 1
                files = audit.inputs(ROOT)
                self.assertEqual(list(files), names)
                self.assertEqual(files[names[0]], ROOT / "Content/Eidolon/Maps/CampaignChapter04.umap")
        ue, _ = generated()
        with self.assertRaisesRegex(ValueError, "loaded world"):
            audit.inspect_level(ue, names[0], Path("CampaignChapter26.umap"))


if __name__ == "__main__":
    unittest.main()
