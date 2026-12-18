"""Drive the checked-out GameModes through Abyss 22–100 and the Guild return."""
import argparse
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory

import optional_reentry
import run


def source():
    sys.path.insert(0, str(run.ROOT / "scripts"))
    import create_route_abyss as abyss

    points = []
    if tuple(abyss.FLOORS) != tuple(range(22, 101)):
        raise ValueError("Check which floors use the route adapter")
    for floor in abyss.FLOORS:
        abyss.validate(floor)
        _, _, anchors = abyss.room(floor)
        for role, cell in anchors.items():
            position = abyss.position(cell, 0 if role == "spawn" else 110)
            points.append(f'    {{"abyss_{floor:03d}_{role}", FVector{position}}},')

    # Reuse the slot, input, chapter binding and serialization seed. Compile the
    # two dungeon GameModes before the unrelated fixture type named Target.
    body = optional_reentry.probe(None)
    before, marker, after = body.partition("struct Target {")
    prefix, end, extra = after.rpartition('#include "optional_reentry.h"')
    if not marker or not end or extra.strip():
        raise ValueError("Check fixture boundaries before running the Guardian probe")
    base = run.SRC / "Dungeons/EidolonAuthoredAbyssGameMode.h"
    route = run.ROUTE / "EidolonRouteAbyssGameMode.h"
    return "\n".join([
        before, '#include "guardian_return_engine.h"',
        run.declarations(base), run.declarations(base.with_suffix(".cpp")),
        "#undef GENERATED_BODY", "#define GENERATED_BODY() using Super = AEidolonAuthoredAbyssGameMode;",
        # Both separate translation units have a file-local locale helper.
        "#define Local AbyssLocal", run.declarations(route), run.declarations(route.with_suffix(".cpp")),
        "#undef Local", marker + prefix,
        "const std::map<FString, FVector> FloorMarkers = {", *points, "};",
        '#include "guardian_return.h"'])


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--sanitize", action="store_true")
    args = cli.parse_args()
    print("STANDALONE: simulated actors, damage signal, slot and OpenLevel. No Unreal runtime.")
    with TemporaryDirectory() as tmp:
        cpp = Path(tmp) / "guardian.cpp"
        exe = cpp.with_suffix("")
        cpp.write_text(source(), encoding="utf-8")
        flags = ["-fsanitize=address,undefined", "-fno-sanitize-recover=all", "-g"] if args.sanitize else []
        subprocess.run(["c++", "-std=c++17", "-Wall", "-Wextra", "-Wshadow", "-Werror", "-pedantic", *flags,
                        "-I", str(run.HERE), "-I", str(run.SRC), str(cpp), "-o", str(exe)], check=True)
        subprocess.run([str(exe)], check=True)
