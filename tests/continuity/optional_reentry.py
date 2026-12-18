"""Probe interrupted optional actions with the real route callbacks, without playing an ending."""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory

import run


def targets(plan_file):
    sys.path.insert(0, str(run.ROOT / "scripts"))
    import route_authoring as authoring

    plan = authoring.project(authoring.source_inventory())
    if plan_file:
        supplied = json.loads(plan_file.read_text(encoding="utf-8"), object_pairs_hook=authoring.unique_keys)
        if authoring.project(supplied, strict=True) != plan:
            raise ValueError("The supplied projection differs from the checked-out generator")
    data = json.dumps(plan, ensure_ascii=False, sort_keys=True, indent=2) + "\n"
    print("Authoring plan SHA-256", hashlib.sha256(data.encode()).hexdigest(), flush=True)
    rows = ["struct Target { int Slot; FString Role; FVector Position; };",
            "const std::map<std::pair<FString, FString>, Target> Targets = {"]
    for scene in plan["chapters"]:
        if scene["package"][-2:] not in {"17", "22", "25", "26"}:
            continue
        actors = {actor["id"]: actor for actor in scene["actors"]}
        for action, binding in scene["actions"].items():
            station = binding["station"]
            slot = authoring.STATIONS.index(station)
            location = tuple(actors[station]["location_cm"])
            rows.append('    {{"%s","%s"},{%d,"%s",FVector%s}},' %
                        (scene["package"], action, slot, binding["role"], location))
    return "\n".join([*rows, "};"])


def probe(plan_file):
    # Reuse the engine boundary, not the four-path main. Borrow only the initial
    # schema-1 checkpoint setup from the native route serialization test.
    body, include, rest = run.source().rpartition('#include "journey.h"')
    if not include or rest.strip():
        raise RuntimeError("Review the standalone probe entry point")
    native = run.read(run.ROUTE / "EidolonCampaignRouteTests.cpp")
    start = native.index("    Initial->Chapter = 4;")
    end = native.index("    FEidolonCampaignRoutePort Port(*Subject.Get());", start)
    return "\n".join([body, targets(plan_file), "void Seed(UEidolonCampaignSave* Initial) {",
                      native[start:end], "}", '#include "optional_reentry.h"'])


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--plan", type=Path, help="Additionally check a previously delivered authoring JSON")
    cli.add_argument("--sanitize", action="store_true")
    args = cli.parse_args()
    print("STANDALONE: authored targets, simulated actor services and an in-memory slot. No Unreal host.")
    with TemporaryDirectory() as directory:
        source = Path(directory) / "reentry.cpp"
        binary = source.with_suffix("")
        source.write_text(probe(args.plan), encoding="utf-8")
        flags = ["-fsanitize=address,undefined", "-fno-sanitize-recover=all", "-g"] if args.sanitize else []
        subprocess.run(["c++", "-std=c++17", "-Wall", "-Wextra", "-Werror", "-pedantic",
                        *flags, "-I", str(run.HERE), "-I", str(run.SRC), str(source), "-o", str(binary)], check=True)
        subprocess.run([str(binary)], check=True)
