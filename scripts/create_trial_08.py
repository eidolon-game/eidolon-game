"""Generate one isolated technical map. Never invoked by campaign packaging."""
import math
from pathlib import Path
import re
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from create_first_descent_floor import create_graybox
from create_route_abyss import light

FOLDER = "/Game/Eidolon/QA"
PACKAGE = FOLDER + "/Trial08"
MODE = "/Script/Eidolon.EidolonTrialGameMode"
RULES = Path(__file__).resolve().parents[1] / "Source/Eidolon/Quest/Trial/EidolonTrialRules.h"
POINTS = {
    "trial_start": (0, 0, 110),
    "trial_motion": (2750, -580, 110),
    "trial_monster": (6400, 0, 110),
    "trial_monster_spawn": (6750, 0, 45),
    "trial_dragon": (8800, 0, 110),
    "trial_dragon_spawn": (9550, 0, 135),
}
# Wall face y=-650. The 14 m gap exceeds both a sprint jump and a dodge.
BLOCKS = {
    "approach": ((1600, 0, -50), (4400, 1300, 100)),
    "basin": ((4500, 0, -500), (1400, 1300, 100)),
    "court": ((8200, 0, -50), (6000, 1300, 100)),
    "trial_wall": ((4400, -700, 140), (3200, 100, 1200)),
    "left_start": ((1100, -700, 140), (3400, 100, 1200)),
    "left_end": ((8600, -700, 140), (5200, 100, 1200)),
    "right": ((5300, 700, 140), (11800, 100, 1200)),
    "back": ((-650, 0, 140), (100, 1300, 1200)),
    "end": ((11250, 0, 140), (100, 1300, 1200)),
}


def validate():
    values = {k: float(v) for k, v in re.findall(r"(WallEntry|Lip|Landing|Release|WallSpeed) = ([\d.]+)", RULES.read_text())}
    def span(block, axis=0):
        pos, size = BLOCKS[block]
        return pos[axis]-size[axis]/2, pos[axis]+size[axis]/2
    entry, lip, landing, release = [values[k] for k in ("WallEntry", "Lip", "Landing", "Release")]
    assert span("approach")[1] == lip and span("court")[0] == landing
    assert span("basin") == (lip, landing) and span("basin", 2)[1] < -150
    assert span("trial_wall")[0] <= entry < lip < landing < release <= span("trial_wall")[1]
    assert 42 < POINTS["trial_motion"][1] - span("trial_wall", 1)[1] < 125
    assert landing - lip > 650 * 2 * 500 / 980
    for name in ("trial_monster", "trial_dragon"):
        spawn = POINTS[name + "_spawn"]
        assert math.dist(spawn, POINTS[name]) > 220 and landing < spawn[0] < span("court")[1]-125
    assert math.dist(POINTS["trial_monster"], POINTS["trial_monster_spawn"]) < 400


def build(ue):
    validate()
    assets = ue.EditorAssetLibrary
    if not assets.does_directory_exist(FOLDER) and not assets.make_directory(FOLDER):
        raise RuntimeError("Cannot create isolated QA directory")
    result = create_graybox(ue, PACKAGE, MODE)
    if result is None:
        raise RuntimeError("Trial08 exists. Use a clean QA checkout. No map overwritten.")
    editor, world, spawn, box = result
    for tag, (where, size) in BLOCKS.items():
        box(tag, where, size)
    for x in (3200, 3680):
        box(f"jump_{x}", (x, -465, 2), (25, 365, 4))
    for label, where in POINTS.items():
        spawn(ue.PlayerStart if label == "trial_start" else ue.TargetPoint, label, where)
    for n, label in enumerate(("trial_motion", "trial_monster", "trial_dragon"), 1):
        x, y, _ = POINTS[label]
        box("pad_" + label, (x, y, 2), (120, 120, 4))
        for yaw in (0, 180):
            sign = spawn(ue.TextRenderActor, f"label_{n}_{yaw}", (x, y, 235))
            sign.set_actor_rotation(ue.Rotator(yaw=yaw), False)
            text = sign.get_component_by_class(ue.TextRenderComponent)
            text.set_text(str(n))
            text.set_world_size(96.)
    for x in range(0, 11201, 700):
        light(ue, spawn, f"trial_light_{x}", (x, 0, 470))
    sun = spawn(ue.DirectionalLight, "trial_sun", (0, 0, 1000))
    sun.set_actor_rotation(ue.Rotator(pitch=-55, yaw=-30), False)
    sun.get_component_by_class(ue.DirectionalLightComponent).set_editor_property("intensity", 6.)
    if not editor.save_map(world, PACKAGE):
        raise RuntimeError("Cannot save Trial08")


if __name__ == "__main__":
    if "--validate" in sys.argv:
        validate()
        print("Trial08 source layout checked. No Unreal map generated.")
    else:
        import unreal
        build(unreal)
