"""Compile the checkout's producer against temporary stand-ins for UE services."""
import hashlib
import json
import os
from pathlib import Path
import re
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / "Source/Eidolon"
FIXTURE = ROOT / "tests/chapter_four"


def body(source, name, indent="", prefix=""):
    """Only complete, uniquely defined functions in the current source layout."""
    pattern = rf"^{indent}\S[^\n]*? {re.escape(prefix + name)}\([^()\n]*\)(?: const)?\s*\{{"
    starts = list(re.finditer(pattern, source, re.MULTILINE))
    if len(starts) != 1:
        raise ValueError(f"Review extraction of {name}: found {len(starts)} definitions")
    start = starts[0]
    end = source.index("\n", start.end())
    if not source[start.end():end].rstrip().endswith("}"):
        end = source.index("\n" + indent + "}\n", start.end()) + len(indent) + 2
    return source[start.start():end] + "\n"


def generate(folder):
    for name in ("CoreMinimal.h", "Subsystems/GameInstanceSubsystem.h", "GameFramework/SaveGame.h",
                 "EidolonCampaignSave.generated.h", "EidolonCampaignSubsystem.generated.h"):
        header = folder / name
        header.parent.mkdir(exist_ok=True)
        header.touch()

    subsystem = (SRC / "EidolonCampaignSubsystem.cpp").read_text(encoding="utf-8")
    prologue = (SRC / "World/EidolonValdrisPrologueGameMode.cpp").read_text(encoding="utf-8")
    producer = "".join(body(subsystem, n, "    ") for n in
                       ("CampaignSlot", "ReadAuthoredAbyssProgress", "RevealNoah"))
    for n in ("LoadCampaign", "WriteCheckpoint", "IsValidCheckpoint", "UsesAuthoredCampaignSlot",
              "ReadRouteCheckpoint", "GetFirstDescentCursor", "GetAuthoredAbyssCompletedFloor",
              "GetAuthoredAbyssRevision", "HasVeyrEvidence", "CommitFirstDescentEvent",
              "BeginValdrisFirstDescent", "RequestFirstDescentSurfaceReturn",
              "CompleteFirstDescentSurfaceReturn", "CommitRivenConversation",
              "FinishSecondDay", "CurrentChapter", "GetObjectiveCount", "GetFloor", "HasFlag"):
        producer += body(subsystem, n, prefix="UEidolonCampaignSubsystem::")
    producer += prologue[prologue.index("    using namespace EidolonFirstDescent;"):
                         prologue.index("    const FName PrologueMap")]
    producer += body(prologue, "IsNoahCheckpoint", "    ")
    producer += body(prologue, "Interact", prefix="AEidolonValdrisPrologueGameMode::")
    print("Compiled producer SHA256", hashlib.sha256(producer.encode()).hexdigest(), flush=True)
    (folder / "producer.inc").write_text(producer, encoding="utf-8")

    # Compare every persisted field in the real save declaration. Do not silently
    # drop a field if the schema or its declaration style changes.
    schema = (SRC / "EidolonCampaignSave.h").read_text(encoding="utf-8")
    fields = re.findall(r"UPROPERTY\(SaveGame\)[^;\n]*? (\w+)(?: = [^;]+)?;", schema)
    if len(set(fields)) != 29 or len(fields) != schema.count("UPROPERTY("):
        raise ValueError("Review the new save schema")
    (folder / "fields.inc").write_text(", ".join("s." + f for f in fields), encoding="utf-8")
    data = json.loads((ROOT / "Content/Eidolon/Data/campaign.json").read_bytes())
    (folder / "chapters.inc").write_text("".join(
        'Chapter(%d, "%s", %d);\n' % (ch["id"], ch["type"], ch["target"])
        for ch in data["chapters"][:4]), encoding="utf-8")


class ChapterFour(unittest.TestCase):
    def test_real_producer(self):
        with tempfile.TemporaryDirectory(prefix="eidolon-entry-") as directory:
            folder = Path(directory)
            generate(folder)
            exe = folder / ("entry.exe" if os.name == "nt" else "entry")
            flags = ["-std=c++17", "-Wall", "-Wextra", "-Werror", "-pedantic"]
            if os.environ.get("ENTRY_SANITIZE") == "1":
                flags += ["-fsanitize=address,undefined", "-fno-sanitize-recover=all",
                          "-fno-omit-frame-pointer", "-no-pie"]
            compile_cmd = [os.environ.get("CXX", "c++"), *flags, "-I", folder, "-I", SRC,
                           FIXTURE / "entry.cpp", "-o", exe]
            subprocess.run(compile_cmd, check=True)
            subprocess.run([exe], check=True)
            if os.environ.get("ENTRY_MUTATIONS") == "1":
                # Mutate only the temporary copy. Require the intended failed assertion,
                # not just an arbitrary compilation failure or a crashed subprocess.
                path = folder / "producer.inc"
                original = path.read_text(encoding="utf-8")
                marker = "Snapshot->Chapter = 4;"
                self.assertEqual(original.count(marker), 1)
                for fault, assertion in (
                    ("State = Snapshot;", "!V1::Read(campaign, 1)"),
                    ("Snapshot->Gold = 0;", "Fields(scene.Active()) == Fields(expected)"),
                    ("WriteCheckpoint(Snapshot);", "Store::Attempts == attempts + 1"),
                ):
                    path.write_text(original.replace(marker, marker + " " + fault), encoding="utf-8")
                    subprocess.run(compile_cmd, check=True)
                    result = subprocess.run([exe], capture_output=True, text=True)
                    self.assertEqual(result.returncode, 1)
                    self.assertIn(assertion, result.stderr)
                    print("DETECTED", fault, result.stderr.strip(), flush=True)


if __name__ == "__main__":
    unittest.main()
