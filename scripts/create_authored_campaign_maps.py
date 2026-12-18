"""Run the authored campaign map generators in order.

Pass --validate with standard Python for structural checks. In the Unreal
editor Python commandlet, omit --validate to create the campaign packages.
"""
import json
import os
import re
import runpy
import sys
from pathlib import Path

SCRIPTS = Path(__file__).resolve().parent
PROJECT = SCRIPTS.parent
GENERATORS = (
    ("create_valdris_prologue.py", None),
    ("create_first_descent_floor.py", None),
    ("create_ossuary_floor.py", "EIDOLON_OSSUARY_INTERACTIVE"),
    ("create_lintel_floor.py", None),
    ("create_sluice_floor.py", None),
    ("create_marrow_ram_floor.py", "EIDOLON_MARROW_INTERACTIVE"),
    ("create_ambulatory_floor.py", None),
    ("create_pillar_hall_floor.py", None),
    ("create_counterweight_vault_floor.py", None),
    ("create_urn_fork_floor.py", None),
    ("create_rootclaw_floor.py", None),
    ("create_buried_forest_entry.py", None),
    ("create_oblique_clearing.py", None),
    ("create_branch_terrace.py", None),
    ("create_fern_basin.py", None),
    ("create_hollow_trunk_plates.py", None),
    ("create_rootlet_canal.py", None),
    ("create_suspended_trunks.py", None),
    ("create_double_clearing.py", None),
    ("create_vein_overlook.py", None),
    ("create_riftroot_arena.py", None),
    ("create_quarry_threshold.py", None),
)


def run_generator(filename, interactive_variable):
    original_path = sys.path[:]
    previous = os.environ.get(interactive_variable) if interactive_variable else None
    try:
        sys.path.insert(0, str(SCRIPTS))
        if interactive_variable:
            os.environ[interactive_variable] = "1"
        return runpy.run_path(str(SCRIPTS / filename), run_name="__main__")
    finally:
        sys.path[:] = original_path
        if interactive_variable:
            if previous is None:
                os.environ.pop(interactive_variable, None)
            else:
                os.environ[interactive_variable] = previous


def check_route(project, generators):
    source = project / "Source/Eidolon/World/EidolonCampaignEntry.h"
    limit = re.search(r"constexpr int LastAuthoredFloor = (\d+);", source.read_text(encoding="utf-8"))
    if not limit or int(limit[1]) != len(generators) - 1:
        raise ValueError("Runtime route limit and campaign generator count disagree")
    plans = project / "Content/Eidolon/Data/Dungeons"
    expected = [f"abyss_{i:03d}_authored.json" for i in range(1, len(generators))]
    if sorted(p.name for p in plans.glob("abyss_[0-9][0-9][0-9]_authored.json")) != expected:
        raise ValueError("Campaign needs exactly one ordered plan per active floor")
    for i, name in enumerate(expected, 1):
        plan = json.loads((plans / name).read_bytes())
        if (plan.get("floor", i) != i or plan.get("id", f"abyss_{i:03d}") != f"abyss_{i:03d}"
                or plan.get("requires_completed_floor", i - 1) != i - 1):
            raise ValueError(f"Wrong floor identity or prerequisite in {name}")


def check_binding(index, interactive, namespace):
    expected = "ValdrisPrologue" if index == 0 else f"AbyssFloor{index:03d}"
    switches = {2: "EIDOLON_OSSUARY_INTERACTIVE", 5: "EIDOLON_MARROW_INTERACTIVE"}
    if interactive != switches.get(index):
        raise ValueError(f"Incorrect interactive switch for {expected}")
    package = namespace.get("INTERACTIVE_PACKAGE" if interactive else "MAP_PACKAGE")
    mode = (namespace.get("INTERACTIVE_MODE_PATH") if interactive
            else namespace.get("MODE_PATH", namespace.get("MODE_CLASS")))
    if package != "/Game/Eidolon/Maps/" + expected:
        raise ValueError(f"Campaign generator does not target {expected}")
    prefix = "/Script/Eidolon."
    if not mode or not mode.startswith(prefix) or "Survey" in mode or "Arena" in mode:
        raise ValueError(f"Missing gameplay mode for {expected}")
    name = mode[len(prefix):]
    source = PROJECT / "Source/Eidolon"
    if not any((source / folder / (name + ".cpp")).is_file() for folder in ("", "Dungeons", "World")):
        raise ValueError(f"Unknown gameplay mode for {expected}: {name}")


def write_package_manifest():
    maps = ["ValdrisPrologue"] + [f"AbyssFloor{floor:03d}" for floor in range(1, len(GENERATORS))]
    for name in maps:
        path = PROJECT / "Content" / "Eidolon" / "Maps" / f"{name}.umap"
        if not path.is_file() or path.stat().st_size == 0:
            raise RuntimeError(f"Campaign generator did not produce a nonempty map at {path}.")

    packages = [f"/Game/Eidolon/Maps/{name}" for name in maps]
    manifest = PROJECT / "Saved" / "EidolonAuthoredMaps.json"
    manifest.parent.mkdir(parents=True, exist_ok=True)
    pending = manifest.with_suffix(".tmp")
    pending.write_text(json.dumps({"startup_map": packages[0], "maps": packages}, indent=2) + "\n", encoding="utf-8")
    pending.replace(manifest)


if __name__ == "__main__":
    sys.path.insert(0, str(SCRIPTS))
    import first_descent_art
    first_descent_art.verify()
    check_route(PROJECT, GENERATORS)
    for index, (filename, interactive_variable) in enumerate(GENERATORS):
        bindings = run_generator(filename, interactive_variable)
        check_binding(index, interactive_variable, bindings)
    if "--validate" not in sys.argv[1:]:
        write_package_manifest()
