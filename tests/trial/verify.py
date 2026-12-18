"""Compile the checked-out Trial08 callbacks with simulated UE services. No asset I/O."""
import argparse
from pathlib import Path
import re
import subprocess
import sys
from tempfile import TemporaryDirectory
from unittest.mock import Mock

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
SRC = ROOT / "Source/Eidolon"
sys.path.insert(0, str(ROOT / "scripts"))
import create_trial_08 as trial


def markers():
    ue = Mock()
    ue.Vector = lambda *xyz: xyz
    ue.Name = str
    ue.EditorAssetLibrary.does_asset_exist.return_value = False
    actors = []

    def spawn(kind, where):
        actor = Mock()
        actor.properties = {}
        actor.set_editor_property.side_effect = actor.properties.__setitem__
        actors.append((kind, where, actor))
        return actor

    ue.get_editor_subsystem.return_value.spawn_actor_from_class.side_effect = spawn
    trial.build(ue)
    editor = ue.EditorLoadingAndSavingUtils
    editor.save_map.assert_called_once_with(editor.new_blank_map.return_value, "/Game/Eidolon/QA/Trial08")
    ue.load_class.assert_called_once_with(None, "/Script/Eidolon.EidolonTrialGameMode")
    lines = []
    for kind, where, actor in actors:
        tags = actor.properties["tags"]
        for tag in tags:
            if tag in trial.POINTS or tag == "trial_wall":
                name = next(cls for cls in ("TargetPoint", "StaticMeshActor", "PlayerStart") if kind is getattr(ue, cls))
                lines.append(f'Add<A{name}>("{tag}",FVector{tuple(where)});')
    assert len(set(lines)) == len(lines) == 7
    authored = (ROOT / "scripts/create_authored_campaign_maps.py").read_text()
    assert "Trial08" not in authored and "create_trial_08" not in authored
    for implementation in (SRC / "Quest/Trial").glob("*.cpp"):
        assert not re.search(r"CampaignSubsystem|SaveGameToSlot|LoadGameFromSlot|RecordObjective|OpenLevel",
                             implementation.read_text())
    ue.EditorAssetLibrary.does_asset_exist.return_value = True
    try:
        trial.build(ue)
    except RuntimeError as error:
        assert "No map overwritten" in str(error)
    else:
        raise AssertionError("Refusing to overwrite is mandatory")
    assert editor.save_map.call_count == 1
    return "\n".join(lines)


def read(path):
    return re.sub(r"^#(?:include .*|pragma once)$", "", (SRC / path).read_text(), flags=re.MULTILINE)


def declaration(path, base, static=None):
    value = read(path)
    assert value.count("GENERATED_BODY()") == 1
    extra = f"using Super = {base}; friend struct Probe;"
    if static:
        extra += f"public: static UClass* StaticClass() {{ static UClass Type{{{static}}}; return &Type; }}"
    return value.replace("GENERATED_BODY()", extra)


def build():
    common = (HERE.parent / "continuity/transport.h").read_text().split("struct FVector")[0]
    common = common.replace("#pragma once", "").replace("struct FMath\n{", """struct FMath
{
    static bool IsFinite(double V) { return std::isfinite(V); }
    static double Abs(double V) { return std::abs(V); }
    static double Square(double V) { return V*V; }""")
    # UHT is unavailable here. Check that the tested function is still marked for Blueprint.
    assert re.search(r"UFUNCTION\([^)]*\bBlueprintPure\b[^)]*\)\s*bool\s+ReadTrialPawnState\(",
                     read("Quest/Trial/EidolonTrialGameMode.h"))
    pawn = read("EidolonCharacter.cpp")
    for action, callback, keys in [
            ("Jump", "StartJump", ("SpaceBar", "Gamepad_FaceButton_Bottom")),
            ("Sprint", "StartSprint", ("LeftShift", "Gamepad_LeftThumbstick")),
            ("Dodge", "Dodge", ("Q", "Gamepad_FaceButton_Right")),
            ("Block", "StartBlock", ("F", "Gamepad_LeftShoulder")),
            ("Light", "LightAttack", ("LeftMouseButton", "Gamepad_RightShoulder")),
            ("Heavy", "HeavyAttack", ("RightMouseButton", "Gamepad_RightTrigger")),
            ("Interact", "Interact", ("E", "Gamepad_FaceButton_Left")),
            ("Restart", "RestartArena", ("R", "Gamepad_FaceButton_Top"))]:
        for key in keys:
            assert f"Map({action}Action, EKeys::{key});" in pawn
        assert f"BindAction({action}Action, ETriggerEvent::Started, this, &AEidolonCharacter::{callback});" in pawn
    for event in ("Completed", "Canceled"):
        assert f"BindAction(BlockAction, ETriggerEvent::{event}, this, &AEidolonCharacter::EndBlock);" in pawn
    assert "Map(ForwardAction, EKeys::W);" in pawn
    assert "Map(ForwardAction, EKeys::Gamepad_LeftY, false, true);" in pawn
    assert "BindAction(ForwardAction, ETriggerEvent::Triggered, this, &AEidolonCharacter::MoveForward)" in pawn
    enemy = read("EidolonArenaEnemy.cpp")
    interaction = read("Quest/EidolonFirstDescentInteraction.cpp")
    dragon = read("Quest/Trial/EidolonTrialDragon.cpp")
    return "\n".join([common, '#include "host.h"',
        '#include "Quest/Trial/EidolonTrialRules.h"',
        '#include "Dungeons/EidolonOssuaryTickRules.h"',
        '#include "Dungeons/EidolonRootclawRules.h"',
        '#include "Dungeons/EidolonRiftrootRules.h"',
        read("EidolonMeleeReach.h"), read("Dungeons/EidolonAbyssActorBindings.h"),
        declaration("EidolonCharacter.h", "ACharacter"), declaration("EidolonArenaEnemy.h", "AActor"),
        declaration("EidolonGameMode.h", "AGameModeBase"), """
        AEidolonGameMode::AEidolonGameMode()=default;
        void AEidolonGameMode::StartPlay(){assert(false);}
        void AEidolonGameMode::Interact(AEidolonCharacter*){assert(false);}
        void AEidolonGameMode::ReloadCheckpoint(){assert(false);}
        void AEidolonGameMode::RecoverMemory(AEidolonCharacter*){assert(false);}
        void AEidolonGameMode::SelectEnding(int32){assert(false);}
        FString AEidolonGameMode::GetPrompt() const {return {};}
        FString AEidolonGameMode::GetDialogue() const {return {};}
        FString AEidolonGameMode::GetNarrative() const {return {};}
        AEidolonCharacter::AEidolonCharacter()=default;
        void AEidolonCharacter::SetupPlayerInputComponent(UInputComponent*){}
        void AEidolonCharacter::PawnClientRestart(){}
        void AEidolonCharacter::UnPossessed(){}
        AEidolonArenaEnemy::AEidolonArenaEnemy()=default;
        void AEidolonArenaEnemy::Tick(float){assert(false);}
        """,
        # Legacy damage receivers intentionally ignore the UE event and instigator.
        '#pragma GCC diagnostic push', '#pragma GCC diagnostic ignored "-Wunused-parameter"',
        enemy[enemy.index("void AEidolonArenaEnemy::Configure"):enemy.index("void AEidolonArenaEnemy::Tick")],
        enemy[enemy.index("float AEidolonArenaEnemy::TakeDamage"):],
        pawn[pawn.index("void AEidolonCharacter::MoveForward"):pawn.index("void AEidolonCharacter::MoveRight")],
        pawn[pawn.index("void AEidolonCharacter::StartJump()"):],
        '#pragma GCC diagnostic pop',
        declaration("Dungeons/EidolonOssuaryTick.h", "AEidolonArenaEnemy", "false"),
        read("Dungeons/EidolonOssuaryTick.cpp"),
        declaration("Quest/Trial/EidolonTrialDragon.h", "AEidolonArenaEnemy", "true"),
        "AEidolonTrialDragon::AEidolonTrialDragon()=default;",
        dragon[dragon.index("void AEidolonTrialDragon::Tick"):],
        read("Quest/EidolonFirstDescentInteraction.h"),
        interaction[interaction.index("bool EidolonQuest::CanReachInteractionTarget"):],
        declaration("Quest/Trial/EidolonTrialGameMode.h", "AEidolonGameMode"),
        read("Quest/Trial/EidolonTrialGameMode.cpp"), '#include "probe.h"'])


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--sanitize", action="store_true")
    args = cli.parse_args()
    if not __debug__:
        raise RuntimeError("Enable assertions for the test")
    with TemporaryDirectory() as tmp:
        folder = Path(tmp)
        (folder / "markers.inl").write_text(markers())
        (folder / "probe.cpp").write_text(build())
        flags = ["-fsanitize=address,undefined", "-fno-sanitize-recover=all", "-g"] if args.sanitize else []
        subprocess.run(["c++", "-std=c++17", "-Wall", "-Wextra", "-Werror", "-pedantic", *flags,
                        "-I", str(HERE), "-I", str(SRC), "-I", tmp, "probe.cpp", "-o", "probe"], cwd=folder, check=True)
        print("Trial08 standalone. Simulated movement samples, traces, controller and editor. Clock disabled.", flush=True)
        subprocess.run([str(folder / "probe")], cwd=folder, check=True)
