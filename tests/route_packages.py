"""Run from the integrated tree. Disk sentinels here are packaging fixtures, never Unreal assets."""
from pathlib import Path
from tempfile import TemporaryDirectory
import json
import re
import sys
import unittest
from types import SimpleNamespace
from unittest.mock import Mock, patch

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "scripts"))
import create_authored_campaign_maps as entry
import create_route_abyss as abyss
import create_route_chapters as chapters


class RouteMaps(unittest.TestCase):
    def test_manifest(self):
        names = (["ValdrisPrologue"] + [f"AbyssFloor{i:03d}" for i in range(1, 101)]
                 + [f"CampaignChapter{n:02d}" for n in range(4, 27)]
                 + [f"StairFloor{i:03d}" for i in range(1, 101)])
        self.assertEqual(len(entry.GENERATORS), 22)
        self.assertEqual(list(abyss.PACKAGES) + list(chapters.PACKAGES), names[22:])
        old = entry.PROJECT
        self.addCleanup(setattr, entry, "PROJECT", old)
        with TemporaryDirectory() as folder:
            entry.PROJECT = Path(folder)
            maps = Path(folder) / "Content/Eidolon/Maps"
            maps.mkdir(parents=True)
            output = Path(folder) / "Saved/EidolonAuthoredMaps.json"
            for name in names[:-1]:
                (maps / (name + ".umap")).write_bytes(b"fixture")
            with self.assertRaisesRegex(RuntimeError, "StairFloor100"):
                entry.write_package_manifest()
            missing = maps / "StairFloor100.umap"
            missing.touch()
            with self.assertRaisesRegex(RuntimeError, "StairFloor100"):
                entry.write_package_manifest()
            self.assertFalse(output.exists())
            missing.write_bytes(b"fixture")
            entry.write_package_manifest()
            data = json.loads(output.read_text())
            self.assertEqual(data["maps"], ["/Game/Eidolon/Maps/" + name for name in names])
            self.assertEqual(data["startup_map"], data["maps"][0])
            ps = (ROOT / "scripts/Package-Windows.ps1").read_text()
            regex = re.search(r"\$Map -cnotmatch '([^']+)'", ps).group(1).replace(r"\z", r"\Z")
            for package in data["maps"]:
                self.assertRegex(package, regex)
            for invalid in ("StairFloor000", "StairFloor101", "CampaignChapter03", "CampaignChapter27", "../Arena"):
                self.assertNotRegex("/Game/Eidolon/Maps/" + invalid, regex)
            self.assertIn("$MapNames.Count -ne 224", ps)
            self.assertIn("Eidolon.exe $StartupMap -EidolonAuthoredCampaign", ps)

    def test_existing_checkpoint_and_encounter_contracts(self):
        # Source regressions only. A real missing slot or spawn needs native play.
        src = ROOT / "Source/Eidolon"
        subsystem = (src / "EidolonCampaignSubsystem.cpp").read_text()
        load = subsystem.split("::LoadCampaign()", 1)[1].split("\n}", 1)[0]
        self.assertNotIn("NewCampaign(", load)
        self.assertLess(load.index("if (!IsValidCheckpoint(Loaded)) return false;"), load.index("State = Loaded;"))
        arena = (src / "EidolonGameMode.cpp").read_text()
        self.assertIn("PendingEnemySlots.IsEmpty() && !HasLiveEncounterEnemies()", arena)
        self.assertIn("FailedSlots.Add(Index)", arena)
        mode = (src / "Quest/Route/EidolonCampaignRouteGameMode.cpp").read_text()
        reload = mode.split("::ReloadCheckpoint()", 1)[1].split("\n}", 1)[0]
        self.assertNotIn("NewCampaign(", reload)
        self.assertLess(reload.index("!Port.Reload()"), reload.index("Travel(ResumeMap(*Subsystem))"))
        self.assertIn("EidolonQuest::CanReachInteractionTarget", mode)
        self.assertIn("if (!HasTarget(Action) || !Near(Player, Action.Station)) continue", mode)
        self.assertIn("ResolvePress(Action", mode)
        self.assertIn("ConfirmDefeat(Opponent.Get(), &Enemy", mode)

    def test_prologue_bindings(self):
        # The companion, warning and first-hand-off map remain integration-owned.
        # Check ordering in their existing call sites independently from fixture actors.
        src = ROOT / "Source/Eidolon"
        floor = (src / "EidolonAbyssFloorGameMode.cpp").read_text()
        day = floor.split("::InteractOnSecondDay(", 1)[1].split("\n}", 1)[0]
        surface = (src / "World/EidolonValdrisPrologueGameMode.cpp").read_text()
        interact = surface.split("::Interact(", 1)[1].split("\n}", 1)[0]
        abyss = (src / "Quest/Route/EidolonRouteAbyssGameMode.cpp").read_text()

        def ordered(code, *markers):
            offset = 0
            for marker in markers:
                self.assertIn(marker, code[offset:])
                offset = code.index(marker, offset) + len(marker)

        ordered(day, "Companion = Riven.Get()", "if (!Companion)",
                "if (!EidolonQuest::CanReachInteractionTarget(Player, *Companion, InteractionDistance)) return",
                "RivenDialogue = Chapter.Dialogue[RivenLine++]", "Campaign.CommitRivenConversation()")
        ordered(interact, "FarewellInteraction.CanReachTarget", "Chapter.Dialogue[FarewellLine++]",
                "Campaign->BeginValdrisFirstDescent()", "chapter_3_riven_spoken", "Anchors.Find(Registration)",
                "!QuestInteraction.CanReachTarget(*Player, *Target, Registration, InteractionRange)) return",
                "if (!bWarningHeard)", "bWarningHeard = true", "return", "Campaign->FinishSecondDay()",
                "QuestInteraction.CanReachTarget(*Player, *Target, Descent", "CompletedFloor + 1",
                "FPackageName::DoesPackageExist(Destination)", "UGameplayStatics::OpenLevel")
        ordered(abyss, "FEidolonCampaignRoutePort::AcceptsDescent", "CanInteractAt(*Player, ReturnExit)",
                "/Game/Eidolon/Maps/CampaignChapter04", "AEidolonCampaignRouteGameMode::ResumeMap(*Campaign)",
                "DoesPackageExist(Destination)", "OpenLevel")
        ordered(surface, "route_guild_door", "AEidolonCampaignRouteGameMode::ResumeMap",
                "DoesPackageExist(Destination)", "OpenLevel")

    def test_generator_assigns_marker_roles(self):
        # Exercise the existing build entry with an editor double. Only properties
        # written to TargetPoints, not labels on decorative actors, authorize input.
        editor, sign = Mock(), Mock()
        engine = SimpleNamespace(Name=str, TargetPoint=object(), TextRenderActor=object(),
                                 PlayerStart=object(), TextRenderComponent=object(),
                                 Rotator=lambda yaw: yaw)
        recorded = {}

        def spawn(kind, label, location):
            if kind != engine.TargetPoint:
                return sign
            self.assertNotIn(label, recorded)
            props = {"tags": [label]}
            recorded[label] = props
            return SimpleNamespace(set_editor_property=props.__setitem__, get_editor_property=props.__getitem__)

        targets = chapters.read_anchors()
        with patch.object(chapters, "create_graybox", return_value=(editor, object(), spawn, Mock())), \
                patch.object(chapters, "light"), patch.object(chapters, "build_shell"):
            for index, name in enumerate(chapters.PACKAGES):
                recorded.clear()
                chapters.build(engine, index, name, targets)
                self.assertEqual(len(recorded), 10)
                self.assertEqual(recorded["route_spawn"]["tags"], ["route_spawn"])
                roles = {}
                for station in range(9):
                    tag = f"route_{station}"
                    tags = recorded[tag]["tags"]
                    self.assertEqual(tags[0], tag)
                    for role in tags[1:]:
                        self.assertNotIn(role, roles)
                        roles[role] = station
                if name in chapters.STAIR:
                    self.assertFalse(roles)
                else:
                    for station, role in targets[int(name[-2:])].values():
                        self.assertEqual(roles[role], station)
                if name == "CampaignChapter17":
                    self.assertEqual([roles["route_target_" + ally] for ally in ("riven", "iris", "selene")],
                                     [1, 2, 3])
                if name == "CampaignChapter26":
                    self.assertEqual((roles["route_target_aurelion"], roles["route_target_origin"]), (3, 5))

    def test_unusable_anchor_contracts(self):
        raw = chapters.ANCHORS.read_text()
        key = "EIDOLON_ROUTE_ANCHOR(17, route_dialogue_17_0, 1, riven)"
        self.assertEqual(raw.count(key), 1)
        for replacement, why in (("", "Unbound dialogue"), (key + "\n" + key, "Duplicate"),
                                 (key.replace(", 1,", ", 9,"), "Invalid"),
                                 (key.replace(", 1,", ", 2,"), "Ambiguous"),
                                 (key.replace("riven", "Riven"), "Malformed")):
            with self.subTest(why=why), patch.object(chapters, "ANCHORS") as table:
                table.read_text.return_value = raw.replace(key, replacement)
                with self.assertRaisesRegex(ValueError, why):
                    chapters.validate()

    def test_blocked_paths(self):
        original = chapters.STATIONS
        self.addCleanup(setattr, chapters, "STATIONS", original)
        chapters.STATIONS = original[:-1] + ((30, 30),)
        with self.assertRaisesRegex(ValueError, "Unreachable"):
            chapters.validate()
        chapters.STATIONS = original[:-1] + (original[0],)
        with self.assertRaisesRegex(ValueError, "overlap"):
            chapters.validate()
        old = abyss.room
        self.addCleanup(setattr, abyss, "room", old)
        cells, gate, anchors = old(22)
        cells.discard((1, -1))
        abyss.room = lambda floor: (cells, gate, anchors)
        with self.assertRaises(ValueError):
            abyss.validate(22)


if __name__ == "__main__":
    unittest.main()
