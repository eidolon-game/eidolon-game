"""Project the chapter generator's TargetPoints to JSON or check a completed projection.

No level I/O. Only an explicitly untagged authoring source can receive role tags.
Use audit_route_chapters_ue.py to inspect actual generated levels in Unreal.
"""
import argparse
from copy import deepcopy
import json
from pathlib import Path
import re
import sys

import create_route_chapters as rooms

TARGET = "/Script/Engine.TargetPoint"
SOURCE = "route_chapter_source"
PLAN = "route_chapter_plan"
STATIONS = tuple(f"route_{i}" for i in range(len(rooms.STATIONS)))
SPAWN = "route_spawn"


def packages():
    return {f"{rooms.MAP_FOLDER}/{name}": name for name in rooms.CHAPTERS}


def contract():
    rooms.validate()
    targets = rooms.read_anchors()
    # The generator validates dialogue counts. Also catch a lost non-dialogue
    # receipt or a collapsed pair of narrative targets in the approved F table.
    if (len({action for scene in targets.values() for action in scene}) != 100
            or sum(len(scene) for scene in targets.values()) != 232):
        raise ValueError("Expected the 100 distinct actions of the F authoring table")
    for chapter, actions, station, role in (
        (17, ("route_eternal_aegis", "route_call_riven", "route_dialogue_17_0"), 1, "riven"),
        (17, ("route_unbound", "route_call_selene", "route_dialogue_17_1"), 3, "selene"),
        (26, ("route_dialogue_26_0", "route_dialogue_26_1"), 3, "aurelion"),
        (26, ("route_aurelion",), 0, "final_battle"),
        (26, ("custodian", "origin", "guild", "freedom"), 5, "origin"),
    ):
        for action in actions:
            if targets[chapter].get(action) != (station, "route_target_" + role):
                raise ValueError(f"Chapter {chapter}: unexpected target for {action}")
    return targets


def source_inventory():
    """Mirror only the numbered markers and spawn produced by rooms.build."""
    chapters = []
    for package in packages():
        actors = []
        for tag, cell in zip(STATIONS + (SPAWN,), rooms.STATIONS + (rooms.SPAWN,)):
            location = rooms.position(cell, 0 if tag == SPAWN else 110)
            actors.append({"id": tag, "class": TARGET, "tags": [tag], "location_cm": list(location)})
        chapters.append({"package": package, "game_mode": rooms.MODE, "actors": actors})
    return {"schema": 1, "kind": SOURCE, "chapters": chapters}


def expected(name, targets):
    # Use the generator's emitted tags but independently reconcile them with
    # the action table. An omission in the generator must not become expected.
    tags = rooms.station_tags(name, targets)
    bindings = targets[int(name[-2:])]
    roles = {tag: [] for tag in STATIONS + (SPAWN,)}
    for index, role in bindings.values():
        if role not in roles[STATIONS[index]]:
            roles[STATIONS[index]].append(role)
    if tags != [[tag, *roles[tag]] for tag in STATIONS]:
        raise ValueError(f"{name}: generator and anchor table disagree")
    return roles, {key: {"station": STATIONS[i], "role": role} for key, (i, role) in bindings.items()}


def check_scene(scene, targets, *, prepare=False):
    """Return a copy. Never add roles during inspection, even on a fully bare map."""
    package = scene["package"]
    name = packages().get(package)
    if not name or scene["game_mode"] != rooms.MODE:
        raise ValueError(f"{package}: unexpected chapter package or game mode")
    roles, actions = expected(name, targets)
    result = deepcopy(scene)
    seen, ids, additions = {}, set(), []
    if not isinstance(result["actors"], list):
        raise ValueError(f"{name}: invalid actor inventory")
    for actor in result["actors"]:
        key, tags = actor["id"], actor["tags"]
        if not isinstance(key, str) or not key or key.casefold() in ids:
            raise ValueError(f"{name}: duplicate or missing actor id {key!r}")
        ids.add(key.casefold())
        if not isinstance(tags, list) or any(not isinstance(t, str) or not t for t in tags):
            raise ValueError(f"{name}/{key}: invalid actor tags")
        stations, assigned = [], set()
        for raw in tags:
            tag = raw.casefold()  # FName comparison is case insensitive.
            station = tag == SPAWN or re.fullmatch(r"route_[0-9]+", tag)
            if not station and not tag.startswith("route_target_"):
                continue  # e.g. route_1_plate and decorative signs
            if tag in seen:
                raise ValueError(f"{name}: duplicate tag {tag} on {seen[tag]} and {key}")
            seen[tag] = key
            if actor.get("class") != TARGET or actor.get("editor_only", False) is not False:
                raise ValueError(f"{name}/{key}: incompatible actor for {tag}")
            if station:
                stations.append(tag)
            else:
                assigned.add(tag)
        if not stations and not assigned:
            continue
        if len(stations) != 1 or stations[0] not in roles:
            raise ValueError(f"{name}/{key}: missing or ambiguous station tag")
        slot = stations[0]
        required = set(roles[slot])
        if prepare and not assigned:
            if required:
                additions.append((tags, roles[slot]))
        elif assigned != required:
            missing, extra = sorted(required - assigned), sorted(assigned - required)
            raise ValueError(f"{name}/{slot}: missing roles {missing}, unexpected roles {extra}")
    missing = sorted(roles.keys() - seen.keys())
    if missing:
        raise ValueError(f"{name}: missing station tags {missing}")
    if additions:
        if any(tag.startswith("route_target_") for tag in seen):
            raise ValueError(f"{name}: partially tagged source")
        for tags, new_roles in additions:
            tags.extend(new_roles)
        return check_scene(result, targets)
    if "actions" in scene and scene["actions"] != actions:
        raise ValueError(f"{name}: stale action mapping")
    result["actions"] = actions
    return result


def project(document, *, strict=False):
    targets = contract()
    kind = document["kind"]
    if (type(document["schema"]) is not int or document["schema"] != 1
            or kind not in (PLAN, SOURCE) or (strict and kind != PLAN)):
        raise ValueError("Expected a completed chapter plan" if strict else "Unknown authoring format")
    scenes = document["chapters"]
    if not isinstance(scenes, list) or [row["package"] for row in scenes] != list(packages()):
        raise ValueError("Expected each chapter 04–26 exactly once in generator order")
    if kind == PLAN and any("actions" not in row for row in scenes):
        raise ValueError("Missing action mapping")
    checked = [check_scene(scene, targets, prepare=kind == SOURCE) for scene in scenes]
    return {**document, "kind": PLAN, "chapters": checked}


def describe(scene):
    assignments = scene["actions"].values()
    return (f'{scene["package"]}  actions={len(assignments)}  '
            f'roles={len({row["role"] for row in assignments})}  '
            f'stations={len(STATIONS)}  spawn=1')


def unique_keys(pairs):
    result = {}
    for key, value in pairs:
        if key in result:
            raise ValueError(f"Duplicate JSON key {key}")
        result[key] = value
    return result


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    mode = cli.add_mutually_exclusive_group(required=True)
    mode.add_argument("--dry-run", action="store_true", help="Project source data without loading levels")
    mode.add_argument("--check", type=Path, help="Strictly validate an existing plan")
    cli.add_argument("--inventory", type=Path, help="Dry-run input instead of the generator's default markers")
    cli.add_argument("--json", action="store_true", help="Emit the complete deterministic plan to stdout")
    args = cli.parse_args()
    if args.check and args.inventory:
        cli.error("--inventory requires --dry-run")
    try:
        path = args.check or args.inventory
        document = (json.loads(path.read_text(encoding="utf-8"), object_pairs_hook=unique_keys)
                    if path else source_inventory())
        report = project(document, strict=args.check is not None)
    except (OSError, TypeError, ValueError, KeyError, IndexError) as error:
        cli.error(str(error))
    if args.json:
        print(json.dumps(report, ensure_ascii=False, sort_keys=True, indent=2))
    else:
        print("SOURCE DATA ONLY. No Unreal map loaded or written.")
        for scene in report["chapters"]:
            print(describe(scene))


if __name__ == "__main__":
    main()
