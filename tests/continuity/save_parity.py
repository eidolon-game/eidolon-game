"""Compare all successful in-memory checkpoint fields against another standalone checkout."""
import argparse
from pathlib import Path
import hashlib
import re
import subprocess
import sys
from tempfile import TemporaryDirectory

# Use a separate Python process per checkout so each runner imports its own map
# generator. Instrument only the test slot, in a temporary translation unit.
TRACE = r"""
#include <fstream>
#include <iomanip>
template<class T> void Value(std::ostream& Out, const T& Number) { Out << +Number; }
void Value(std::ostream& Out, const FString& String) { Out << std::quoted(String.c_str()); }
void Value(std::ostream& Out, const TSet<FName>& Names)
{
    for (const auto& Name : Names) Value(Out, Name);
}
void Value(std::ostream& Out, const TMap<FName, int32>& Pairs)
{
    for (const auto& Pair : Pairs) { Value(Out, Pair.first); Out << '=' << Pair.second << ','; }
}
void Record(const UEidolonCampaignSave& Save)
{
    static std::ofstream Out("snapshots.txt");
    FIELDS
    Out << '\n';
    assert(Out.good());
}
"""


def capture(root, temp):
    fixture = root / "tests/continuity"
    src = root / "Source/Eidolon"
    command = 'import run; from pathlib import Path; import sys; Path(sys.argv[1]).write_text(run.source())'
    cpp = temp / "probe.cpp"
    subprocess.run([sys.executable, "-B", "-c", command, str(cpp)], cwd=fixture, check=True)
    source = cpp.read_text()
    fields = re.findall(r"UPROPERTY\(SaveGame\) [^;=]+? (\w+)\s*(?:=|;)", source)
    if not fields or len(fields) != source.count("UPROPERTY(SaveGame)"):
        raise ValueError("Review SaveGame fields")
    dump = "\n".join(f'Out << "{field}="; Value(Out, Save.{field}); Out << "|";' for field in fields)
    slot = (fixture / "slot.h").read_text()
    if slot.count("Slot = *State;") != 1 or source.count('#include "slot.h"') != 1:
        raise ValueError("Review the standalone slot boundary")
    (temp / "slot.h").write_text(slot.replace("Slot = *State;", "Slot = *State; Record(*Slot);"))
    cpp.write_text(source.replace('#include "slot.h"', TRACE.replace("FIELDS", dump) + '\n#include "slot.h"'))
    exe = temp / "probe"
    subprocess.run(["c++", "-std=c++17", "-Wall", "-Wextra", "-Werror", "-pedantic",
                    "-I", str(fixture), "-I", str(src), str(cpp), "-o", str(exe)], check=True)
    subprocess.run([str(exe)], cwd=temp, check=True)
    return (temp / "snapshots.txt").read_bytes()


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("baseline", type=Path, help="Game directory with the earlier tests/continuity/run.py")
    args = cli.parse_args()
    current = Path(__file__).resolve().parents[2]
    previous = args.baseline.resolve()
    if current == previous:
        cli.error("Supply a separate baseline checkout")
    with TemporaryDirectory() as first, TemporaryDirectory() as second:
        old = capture(previous, Path(first))
        new = capture(current, Path(second))
    if not new or new != old:
        rows = zip(old.splitlines(), new.splitlines())
        index = next((n for n, (a, b) in enumerate(rows, 1) if a != b), None)
        raise SystemExit(f"Checkpoint mismatch at {index or 'stream length'}")
    print("Identical standalone snapshots:", len(new.splitlines()), "sha256", hashlib.sha256(new).hexdigest())
