"""Generate the temporary chapter sets and ascension rooms for the authored slot."""
from pathlib import Path
import json
import math
import re
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from create_first_descent_floor import MAP_FOLDER, build_shell, create_graybox, visit
from create_route_abyss import HEIGHT, SIZE, light, position

MODE = "/Script/Eidolon.EidolonCampaignRouteGameMode"
CHAPTERS = tuple(f"CampaignChapter{chapter:02d}" for chapter in range(4, 27))
STAIR = tuple(f"StairFloor{floor:03d}" for floor in range(1, 101))
PACKAGES = CHAPTERS + STAIR
MANIFEST = Path(__file__).resolve().parents[1] / "Content/Eidolon/Data/campaign.json"
STATIONS = ((2, 0), (2, -2), (4, -2), (6, -2), (6, 2), (7, 0), (2, 2), (4, 2), (1, 1))
START = (0, 0)
SPAWN = (5, 0)


ANCHORS = Path(__file__).resolve().parents[1] / "Source/Eidolon/Quest/Route/EidolonRouteAnchors.inl"


def read_anchors():
    """Read the same action bindings that are compiled into the route adapter."""
    pattern = re.compile(r"EIDOLON_ROUTE_ANCHOR[(]([0-9]+), ([a-z][a-z0-9_]*), ([0-9]+), ([a-z][a-z0-9_]*)[)]")
    targets = {chapter: {} for chapter in range(4, 27)}
    for line in ANCHORS.read_text(encoding="utf-8").splitlines():
        if not line.strip() or line.lstrip().startswith("//"):
            continue
        match = pattern.fullmatch(line.strip())
        if not match:
            raise ValueError(f"Malformed route anchor {line!r}")
        chapter, action, station, role = match.groups()
        chapter, station = int(chapter), int(station)
        if (chapter and chapter not in targets) or station >= len(STATIONS):
            raise ValueError(f"Invalid route anchor {line}")
        for scene in ([chapter] if chapter else targets):
            if action in targets[scene]:
                raise ValueError(f"Duplicate route action {action} in {scene}")
            tag = "route_target_" + role
            if any(name == tag and index != station for index, name in targets[scene].values()):
                raise ValueError(f"Ambiguous route target {tag} in {scene}")
            targets[scene][action] = station, tag
    return targets


def station_tags(name, targets):
    tags = [[f"route_{station}"] for station in range(len(STATIONS))]
    if name in CHAPTERS:
        for station, tag in targets[int(name[-2:])].values():
            if tag not in tags[station]:
                tags[station].append(tag)
    elif name not in STAIR:
        raise ValueError(f"Unknown package {name}")
    return tags


def room(index):
    # Keep a clear melee lane through the centre. Vary perimeter recesses only.
    cells = {(x, y) for x in range(9) for y in range(-2, 3)}
    for bit, x in enumerate(range(1, 8)):
        if (index + 1) & (1 << bit):
            sign = 1 if x % 2 else -1
            cells.update({(x, 3 * sign), (x, 4 * sign)})
    return cells


def validate():
    data = json.loads(MANIFEST.read_text(encoding="utf-8"))
    targets = read_anchors()
    by_id = {chapter["id"]: chapter for chapter in data["chapters"]}
    combat = {4: ("dungeon", 1), 5: ("giant", 1), 7: ("giant", 100), 9: ("titan", 1),
              23: ("dungeon", 1), 25: ("boss", 1), 26: ("boss", 1)}
    for chapter in range(4, 27):
        record = by_id[chapter]
        if (record["type"], record["target"]) != combat.get(chapter, (record["type"], 0)):
            raise ValueError(f"Check route producer for chapter {chapter}")
        dialogue = {action for action in targets[chapter] if action.startswith("route_dialogue_")}
        expected = {f"route_dialogue_{chapter}_{i}" for i in range(len(record["dialogue"]))}
        if chapter == 6:
            expected = set()
            if len(record["dialogue"]) != 2 or not {"route_edran_met", "lost_memories"} <= targets[chapter].keys():
                raise ValueError("Missing Edran interaction")
        if len(record["dialogue"]) < 2 or dialogue != expected:
            raise ValueError(f"Unbound dialogue in chapter {chapter}")
    if {e["id"]: set(e.get("requires", [])) for e in data["endings"]} != {
            "custodian": set(), "origin": set(), "guild": set(),
            "freedom": {"lost_memories", "eidolon_aid", "origin_truth"}}:
        raise ValueError("Ending contract changed")
    footprints = set()
    for index, name in enumerate(PACKAGES):
        cells = room(index)
        if visit(cells, START) != cells or not set(STATIONS + (SPAWN,)) <= cells:
            raise ValueError(f"Unreachable interaction in {name}")
        if len(set(STATIONS)) != 9 or SPAWN in STATIONS or START in STATIONS:
            raise ValueError("Interaction and spawn bindings overlap")
        if min(math.dist(SPAWN, station) * SIZE for station in STATIONS) <= 180 + 125 + 42:
            raise ValueError("No clearance for a boss near an interaction")
        footprints.add(frozenset(cells))
    if len(footprints) != len(PACKAGES):
        raise ValueError("Repeated perimeter")


def build(unreal, index, name, targets):
    package = MAP_FOLDER + "/" + name
    result = create_graybox(unreal, package, MODE)
    if result is None:
        raise RuntimeError(f"Stale generated map: {package}")
    editor, world, spawn, box = result
    build_shell({"cell_cm": SIZE, "height_cm": HEIGHT}, room(index), box)
    spawn(unreal.PlayerStart, "route_start", position(START, 110))
    spawn(unreal.TargetPoint, "route_spawn", position(SPAWN, 0))
    bindings = station_tags(name, targets)
    for station, cell in enumerate(STATIONS):
        tag = f"route_{station}"
        marker = spawn(unreal.TargetPoint, tag, position(cell, 110))
        marker.set_editor_property("tags", [unreal.Name(value) for value in bindings[station]])
        tags = [str(value) for value in marker.get_editor_property("tags")]
        if tags != bindings[station]:
            raise RuntimeError(f"Missing target tags in {name} at {tag}")
        box(tag + "_plate", position(cell, 1), (160, 160, 2))
        light(unreal, spawn, tag + "_light", position(cell, HEIGHT - 70))
        for yaw in (0, 180):
            sign = spawn(unreal.TextRenderActor, f"{tag}_sign_{yaw}", position(cell, 205))
            sign.set_actor_rotation(unreal.Rotator(yaw=yaw), False)
            text = sign.get_component_by_class(unreal.TextRenderComponent)
            text.set_text(str(station + 1))
            text.set_world_size(70.0)
    if not editor.save_map(world, package):
        raise RuntimeError(f"Cannot save {package}")


def generate(validate_only):
    validate()
    print(f"Validated {len(CHAPTERS)} chapter sets, {len(STAIR)} Stair rooms and nine station bindings.")
    if not validate_only:
        import unreal
        targets = read_anchors()
        for index, name in enumerate(PACKAGES):
            build(unreal, index, name, targets)


if __name__ == "__main__":
    generate("--validate" in sys.argv[1:])
