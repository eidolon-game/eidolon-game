"""Generate the native Valdris prologue courtyard, or validate its layout without Unreal."""

import math
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
import first_descent_art

MAP_FOLDER = "/Game/Eidolon/Maps"
MAP_PACKAGE = MAP_FOLDER + "/ValdrisPrologue"
MODE_CLASS = "/Script/Eidolon.EidolonValdrisPrologueGameMode"
FLOOR_SIZE = (3600, 2600)

START = (-1300, -280, 110)
ANCHORS = {
    "veyr_farewell": (-1330, -420, 110),
    "veyr_reveal_door": (-1120, -350, 110),
    "guild_registration": (-150, 390, 110),
    "guild_dormitory": (450, 390, 110),
    "abyss_entrance": (1330, -500, 110),
}
VOLUMES = {
    "bench": ((-1554, -597, 26), (160, 43, 52)),
    "house": ((-1370, -880, 150), (570, 500, 300)),
    "guild": ((105, 753, 229), (1130, 624, 458)),
    "abyss_facade": ((1530, -620, 253), (240, 470, 506)),
}


LIGHTS = {
    "veyr_farewell": ((-1330,-420,290),3200,1800,640),
    "veyr_reveal_door": ((-1120,-350,290),3200,1800,640),
    "guild_registration": ((-150,306,292),3900,1950,520),
    "guild_dormitory": ((450,344,240),2850,1130,385),
    "abyss_entrance": ((1285,-571,273),6950,1720,480),
}


def validate():
    locations = [START, *ANCHORS.values()]
    if len(set(locations)) != len(locations):
        raise ValueError("Each prologue interaction requires a distinct location.")
    for x, y, z in locations:
        if abs(x) >= FLOOR_SIZE[0] / 2 - 100 or abs(y) >= FLOOR_SIZE[1] / 2 - 100 or z != 110:
            raise ValueError(f"Invalid walking position: {(x, y, z)}")
        for name, ((cx, cy, _), (width, depth, _)) in VOLUMES.items():
            if abs(x - cx) <= width / 2 + 42 and abs(y - cy) <= depth / 2 + 42:
                raise ValueError(f"Walking position {(x, y, z)} intersects {name}")
    if math.dist(START, ANCHORS["veyr_farewell"]) > 220:
        raise ValueError("The player must start within reach of the farewell anchor.")


def build(unreal):
    assets = unreal.EditorAssetLibrary
    if assets.does_asset_exist(MAP_PACKAGE):
        unreal.log("Reusing the existing Valdris prologue map.")
        return

    place = first_descent_art.prepare(unreal, first_descent_art.CITY, "Family")
    mode = unreal.load_class(None, MODE_CLASS)
    if not mode:
        raise RuntimeError("Build EidolonEditor to load the Valdris prologue GameMode.")
    if not assets.does_directory_exist(MAP_FOLDER) and not assets.make_directory(MAP_FOLDER):
        raise RuntimeError("Could not create the Maps folder.")

    editor = unreal.EditorLoadingAndSavingUtils
    world = editor.new_blank_map(False)
    if not world:
        raise RuntimeError("Could not create the Valdris prologue map.")
    settings = unreal.GameplayStatics.get_actor_of_class(world, unreal.WorldSettings)
    if not settings:
        raise RuntimeError("The Valdris prologue map has no WorldSettings.")
    settings.set_editor_property("default_game_mode", mode)

    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    cube = unreal.load_asset("/Engine/BasicShapes/Cube.Cube")
    if not cube:
        raise RuntimeError("Could not load the Unreal basic cube.")

    def spawn(actor_type, label, position, rotation=(0, 0, 0)):
        actor = actors.spawn_actor_from_class(
            actor_type, unreal.Vector(*position), unreal.Rotator(*rotation)
        )
        if not actor:
            raise RuntimeError(f"Could not place {label}.")
        actor.set_actor_label(label)
        return actor

    def box(label, position, size):
        actor = spawn(unreal.StaticMeshActor, label, position)
        component = actor.static_mesh_component
        if not component.set_static_mesh(cube):
            raise RuntimeError(f"Could not assign the cube mesh to {label}.")
        component.set_collision_profile_name("BlockAll")
        actor.set_actor_scale3d(unreal.Vector(*(axis / 100 for axis in size)))
        if label != "house":
            actor.set_actor_hidden_in_game(True)

    width, depth = FLOOR_SIZE
    box("street_ground", (0, 0, -25), (width, depth, 50))
    for edge in (-1, 1):
        box(f"wall_east_west_{edge}", (edge * width / 2, 0, 380), (44, depth + 44, 760))
        box(f"wall_north_south_{edge}", (0, edge * depth / 2, 380), (width, 44, 760))
    for label, (position, size) in VOLUMES.items():
        box(label, position, size)

    # Facing in centimetres. Existing target IDs, bench, house and reveal remain fixed.
    place(spawn, "Court", "valdris_stone_court", (0,0,0))
    place(spawn, "Hall", "valdris_hall", (105,475,0), -90)
    place(spawn, "Descent", "valdris_descent", (1450,-620,0), 180)
    place(spawn, "Veyr", "veyr_front", (-1370,-630,0), 90)
    place(spawn, "Toy", "veyr_after_reveal", (-1554,-598,52.2), 90, hidden=True)

    for label, position in ANCHORS.items():
        actor = spawn(unreal.TargetPoint, label, position)
        actor.set_editor_property("tags", [unreal.Name(label)])
        # Keep domestic fixtures fixed for the before/after continuity benchmark.
        origin, kelvin, strength, radius = LIGHTS[label]
        lamp = spawn(unreal.PointLight, f"light_{label}", origin)
        light = lamp.get_component_by_class(unreal.PointLightComponent)
        light.set_mobility(unreal.ComponentMobility.MOVABLE)
        light.set_editor_property("use_temperature", True)
        light.set_editor_property("temperature", float(kelvin))
        light.set_editor_property("intensity", float(strength))
        light.set_editor_property("attenuation_radius", float(radius))
    # Navigation text belongs to the localized HUD. No floating bilingual labels.
    spawn(unreal.PlayerStart, "valdris_player_start", START, (0, 0, -100))
    light = spawn(unreal.DirectionalLight, "sun", (0, 0, 700), (0, -35, -25))
    light.get_component_by_class(unreal.DirectionalLightComponent).set_editor_property("intensity", 6.0)

    if not editor.save_map(world, MAP_PACKAGE):
        raise RuntimeError("Could not save the Valdris prologue map.")


if __name__ == "__main__":
    validate()
    if "--validate" in sys.argv[1:]:
        print("Validated the Valdris prologue layout and five distinct interaction points.")
    else:
        import unreal

        build(unreal)
