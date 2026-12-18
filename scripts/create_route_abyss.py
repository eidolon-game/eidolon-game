"""Provisional Abyss 22–100. Keep package names and replace rooms individually."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from create_first_descent_floor import MAP_FOLDER, build_shell, create_graybox, visit

MODE = "/Script/Eidolon.EidolonRouteAbyssGameMode"
FLOORS = range(22, 101)
PACKAGES = tuple(f"AbyssFloor{floor:03d}" for floor in FLOORS)
SIZE = 360
HEIGHT = 510


def room(floor):
    if floor not in FLOORS:
        raise ValueError(f"Outside the provisional descent: {floor}")
    # The central lane stays wide enough for a 250 cm boss. Vary the approach
    # and side galleries without depending on navmesh for basic melee pursuit.
    index = floor - 22
    depth = 7 + index % 4
    left = 1 + index // 4 % 3
    right = 1 + index // 12 % 3
    lane = index // 36 - 1
    cells = {(x, y) for x in range(2, depth) for y in range(-left, right + 1)}
    cells.update({(0, lane), (1, lane), (depth, 0), (depth + 1, 0)})
    gate = ((depth - 1, 0), (depth, 0))
    anchors = {"player_start": (0, lane), "checkpoint_start": (1, lane),
               "encounter": (3, 0), "spawn": (depth - 2, 0), "exit": (depth + 1, 0)}
    if floor == 70:
        anchors["lever"] = (depth - 1, 1)
    return cells, gate, anchors


def validate(floor):
    cells, gate, anchors = room(floor)
    if len(set(anchors.values())) != len(anchors) or not set(anchors.values()) <= cells:
        raise ValueError(f"Bad bindings on floor {floor}")
    for start in ("player_start", "checkpoint_start"):
        closed = visit(cells, anchors[start], frozenset(gate))
        if (not (set(anchors.values()) - {anchors["exit"]}) <= closed
                or anchors["exit"] in closed or visit(cells, anchors[start]) != cells):
            raise ValueError(f"Broken gate at floor {floor} from {start}")
    if anchors["spawn"][0] - anchors["encounter"][0] < 2:
        raise ValueError("Spawn overlaps the encounter")
    return cells


def position(cell, z):
    return tuple((v + 0.5) * SIZE for v in cell) + (z,)


def light(unreal, spawn, name, pos):
    actor = spawn(unreal.PointLight, name, pos)
    component = actor.get_component_by_class(unreal.PointLightComponent)
    component.set_mobility(unreal.ComponentMobility.MOVABLE)
    component.set_editor_property("intensity", 3200.0)
    component.set_editor_property("attenuation_radius", 1150.0)


def build(unreal, floor):
    prefix = f"abyss_{floor:03d}_"
    path = f"{MAP_FOLDER}/AbyssFloor{floor:03d}"
    result = create_graybox(unreal, path, MODE)
    if result is None:
        raise RuntimeError(f"Stale generated map: {path}")
    editor, world, spawn, box = result
    cells, gate, anchors = room(floor)
    build_shell({"cell_cm": SIZE, "height_cm": HEIGHT}, cells, box)
    box(prefix + "gate", (gate[1][0] * SIZE, SIZE / 2, HEIGHT / 2), (36, SIZE, HEIGHT), movable=True)
    for name, cell in anchors.items():
        kind = unreal.PlayerStart if name.endswith("_start") else unreal.TargetPoint
        spawn(kind, prefix + name, position(cell, 0 if name == "spawn" else 110))
        if name != "checkpoint_start":
            light(unreal, spawn, prefix + name + "_light", position(cell, HEIGHT - 50))
        if name in ("encounter", "exit", "lever"):
            box(prefix + name + "_plate", position(cell, 1), (144, 144, 2))
    if floor == 70:
        x, y, _ = position(anchors["lever"], 0)
        box("placeholder_statue", (x + 100, y, 190), (68, 80, 380))
        for sign in (-1, 1):
            box(f"placeholder_attendant_{sign}", (x + 80, y + sign * 90, 45), (42, 42, 90))
    if not editor.save_map(world, path):
        raise RuntimeError(f"Cannot save {path}")


def generate(validate_only):
    layouts = {frozenset(validate(floor)) for floor in FLOORS}
    if len(layouts) != len(FLOORS):
        raise ValueError("Duplicate footprints")
    print(f"Validated {len(layouts)} provisional Abyss footprints, closed gates and recovery starts.")
    if not validate_only:
        import unreal
        for floor in FLOORS:
            build(unreal, floor)


if __name__ == "__main__":
    generate("--validate" in sys.argv[1:])
