"""Check bilingual route guidance and checkpoint visibility. No Unreal runtime or ending selection."""
import argparse
import json
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

import optional_reentry
import run


def replace_once(text, token, value):
    if text.count(token) != 1:
        raise ValueError(f"Review the guidance fixture boundary at {token}")
    return text.replace(token, value)


def source():
    # Reuse the real campaign methods, initial checkpoint and room fixture only.
    body = optional_reentry.probe(None)
    room = run.read(run.HERE / "optional_reentry.h")
    body = replace_once(body, '#include "optional_reentry.h"',
                        room[:room.index("void ChooseIris()")] + '\n#include "guidance.h"')

    # The older fixture has an empty base narrative and an Italian-only locale.
    # Compile the actual base getter too, adapting only the fake actor type.
    scene = run.read(run.HERE / "scene.h").replace("#pragma once", "")
    scene = replace_once(scene, "inline bool IsItalian() { return true; }",
                         "bool Italian = true; bool IsItalian() { return Italian; }")
    scene = replace_once(scene, "virtual FString GetNarrative() const { return {}; }",
                         "virtual FString GetNarrative() const;")
    base = run.read(run.SRC / "EidolonGameMode.cpp")
    helper = base[base.index("    UEidolonCampaignSubsystem* Campaign(const AActor* Actor)"):
                  base.index("\n}\n\nbool AEidolonGameMode::IsEncounterClear")]
    getter = base[base.index("FString AEidolonGameMode::GetNarrative()"):
                  base.index("FString AEidolonGameMode::GetDialogue()")]
    body = replace_once(body, '#include "scene.h"', scene + "\n" +
                        helper.replace("const AActor*", "const AEidolonGameMode*") + "\n" + getter)

    # Mirror LoadDefinitions' field selection, including the objective drawn
    # independently by the shared HUD. The JSON loader is still a test boundary.
    data = json.loads((run.ROOT / "Content/Eidolon/Data/campaign.json").read_text(encoding="utf-8"))
    def localized(record, it, en):
        values = [record[key] for key in (it, en)]
        if not all(value.strip() for value in values):
            raise ValueError(f"Missing translation for {it}/{en}")
        return "(IsItalian() ? %s : %s)" % tuple(json.dumps(v, ensure_ascii=False) for v in values)

    rows = []
    for index, item in enumerate(data["chapters"][3:], start=3):
        rows.append(f"{{ auto& C = Chapters[{index}];")
        for field, it, en in (("Title", "title", "title_en"), ("Region", "region", "region_en"),
                              ("Objective", "objective_it", "objective")):
            rows.append(f"C.{field} = {localized(item, it, en)};")
        for line, record in enumerate(item["dialogue"]):
            speaker = localized(record, "speaker", "speaker_en")
            text = localized(record, "text", "text_en")
            rows.append(f'C.Dialogue[{line}] = FString({speaker}) + ": " + {text};')
        rows.append("}")
    return replace_once(body, "return true; }\nbool UEidolonCampaignSubsystem::NewCampaign()",
                        "\n".join(rows) + "\nreturn true; }\nbool UEidolonCampaignSubsystem::NewCampaign()")


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--report", type=Path, help="Write a tab-separated review of both locales")
    args = cli.parse_args()
    with TemporaryDirectory() as tmp:
        cpp = Path(tmp) / "guidance.cpp"
        cpp.write_text(source(), encoding="utf-8")
        exe = cpp.with_suffix("")
        subprocess.run(["c++", "-std=c++17", "-Wall", "-Wextra", "-Werror", "-pedantic",
                        "-I", str(run.HERE), "-I", str(run.SRC), str(cpp), "-o", str(exe)], check=True)
        result = subprocess.run([str(exe)], stdout=subprocess.PIPE, encoding="utf-8")
        if args.report:
            args.report.write_text(result.stdout, encoding="utf-8")
        result.check_returncode()
