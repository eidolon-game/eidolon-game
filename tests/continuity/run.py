"""Build a standalone contract probe against the checked-out game, never an Unreal build."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import subprocess
import sys
from tempfile import TemporaryDirectory

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
SRC = ROOT / "Source/Eidolon"
ROUTE = SRC / "Quest/Route"


def read(path):
    source = path.read_text(encoding="utf-8")
    print(f"{path.relative_to(ROOT)} {hashlib.sha256(source.encode()).hexdigest()[:12]}", flush=True)
    return source


def declarations(path):
    # The production declarations (including every SaveGame field) are the ABI
    # under test. Only the Unreal includes and reflection macros live outside it.
    return re.sub(r"^#(?:include .*|pragma once)$", "", read(path), flags=re.MULTILINE)


def controls():
    sys.path.insert(0, str(ROOT / "scripts"))
    import create_route_chapters as rooms
    rooms.validate()
    points = [rooms.position(cell, 110) for cell in rooms.STATIONS]
    points.extend([rooms.position(rooms.SPAWN, 0), rooms.position(rooms.START, 110)])
    positions = "const FVector Positions[] = {" + ",".join("FVector" + str(p) for p in points) + "};"
    targets = rooms.read_anchors()
    tags = ["void BindFixtureTags(const FString& Level, int Index, AActor& Marker) {",
            '    if (Index == 9) { Marker.Tags.Add("route_spawn"); return; }',
            '    Marker.Tags.Add(FString::Printf("route_%d", Index));']
    for name in rooms.CHAPTERS:
        tags.append(f'    if (Level == "{name}") {{')
        for i, values in enumerate(rooms.station_tags(name, targets)):
            for tag in values[1:]:
                tags.append(f'        if (Index == {i}) Marker.Tags.Add("{tag}");')
        tags.append("    }")
    tags.append("}")
    character = read(SRC / "EidolonCharacter.cpp")
    callbacks = []
    for method in ("Interact", "RecoverMemory", "RestartArena", "ChooseOne", "ChooseTwo", "ChooseThree", "ChooseFour"):
        token = f"AEidolonCharacter::{method}"
        if f"ETriggerEvent::Started, this, &{token});" not in character:
            raise RuntimeError(f"Missing input binding for {method}")
        start = character.index(f"void {token}()")
        callbacks.append(character[start:character.index("}", start) + 1])
    mode = read(ROUTE / "EidolonCampaignRouteGameMode.cpp")
    # Italian locale in the stub. Compile the rest of the GameMode unmodified.
    return "\n".join([positions, *tags, declarations(SRC / "Dungeons/EidolonAbyssActorBindings.h"),
                      *callbacks, declarations(ROUTE / "EidolonCampaignRouteGameMode.h"),
                      "namespace {", mode[mode.index("    const TCHAR* Local("):]])


def source():
    save = declarations(SRC / "EidolonCampaignSave.h")
    fields = re.findall(r"UPROPERTY\(SaveGame\) [^;=]+? (\w+)\s*(?:=|;)", save)
    if len(fields) != save.count("UPROPERTY(") or len(fields) < 20:
        raise RuntimeError("Unrecognized save declaration. Review the fixture before continuing.")
    equal = " &&\n".join(f"a.{name} == b.{name}" for name in fields)
    header = declarations(SRC / "EidolonCampaignSubsystem.h")
    code = read(SRC / "EidolonCampaignSubsystem.cpp")
    # Keep the game methods verbatim. Replace only the engine JSON loader and
    # locale helper. Missing boundaries or changed dependencies fail the probe.
    a = code.index("namespace\n{")
    b = code.index("    FString ReadText(", a)
    c = code.index("    bool ResolveRegion(", b)
    d = code.index("bool UEidolonCampaignSubsystem::LoadDefinitions()", c)
    e = code.index("bool UEidolonCampaignSubsystem::NewCampaign()", d)
    data = json.loads(read(ROOT / "Content/Eidolon/Data/campaign.json"))
    if [r["id"] for r in data["chapters"]] != list(range(1, 27)):
        raise RuntimeError("Chapter numbering has changed.")
    endings = {e["id"]: e for e in data["endings"]}
    if (len(data["endings"]) != 4 or set(endings) != {"custodian", "origin", "guild", "freedom"}
            or set(endings["freedom"]["requires"]) != {"lost_memories", "eidolon_aid", "origin_truth"}
            or not all(e["epilogue"] and e["epilogue_en"] for e in endings.values())):
        raise RuntimeError("Reconcile ending definitions with the continuity tests.")
    print(f"Comparing all {len(fields)} save fields", flush=True)
    loader = ["bool UEidolonCampaignSubsystem::LoadDefinitions() {"]
    for item in data["chapters"]:
        texts = [json.dumps(row["speaker"] + ": " + row["text"], ensure_ascii=False)
                 for row in item["dialogue"]]
        loader.append("Chapters.push_back({%d,%d,{},{},{},%s,%d,{%s}});" %
                      (item["id"], item["act"], json.dumps(item["type"]), item["target"], ",".join(texts)))
    for ending in data["endings"]:
        loader.append("Epilogues[%s] = %s;" % (json.dumps(ending["id"]), json.dumps(ending["epilogue"], ensure_ascii=False)))
    loader.append("return true; }")
    return "\n".join([
        '#include "transport.h"', save, header,
        "bool Same(const UEidolonCampaignSave& a, const UEidolonCampaignSave& b) { return " + equal + "; }",
        '#include "scene.h"', '#include "slot.h"', code[a:b], code[c:d], *loader, code[e:],
        declarations(SRC / "Quest/EidolonFirstDescentInteraction.h"),
        declarations(SRC / "Quest/EidolonFirstDescentInteraction.cpp"),
        declarations(ROUTE / "EidolonCampaignRoutePort.h"), controls(),
        '#include "journey.h"'
    ])


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--sanitize", action="store_true")
    args = cli.parse_args()
    print("STANDALONE: game transition methods + fixture maps, controls and memory slots. No Unreal runtime.")
    with TemporaryDirectory() as tmp:
        cpp = Path(tmp) / "probe.cpp"
        exe = cpp.with_suffix("")
        cpp.write_text(source(), encoding="utf-8")
        flags = ["-fsanitize=address,undefined", "-fno-sanitize-recover=all", "-g"] if args.sanitize else []
        subprocess.run(["c++", "-std=c++17", "-Wall", "-Wextra", "-Werror", "-pedantic",
                        *flags, "-I", str(HERE), "-I", str(SRC), str(cpp), "-o", str(exe)], check=True)
        subprocess.run([str(exe)], check=True)
