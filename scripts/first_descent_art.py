"""Validate First Descent source assets and place calibrated, cosmetic meshes."""
from hashlib import sha256
from itertools import product
import json
import math
from pathlib import Path
import sys
import wave

sys.path.insert(0, str(Path(__file__).resolve().parent))
from import_mine_borer import bounds_error, convert_bounds, glb_document, import_asset, resolve_axes

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "ContentSource/FirstDescent"
DEST = "/Game/Eidolon/FirstDescent"
CITY = ("Veyr", "Toy", "Hall", "Court", "Descent")
MESHES = {*CITY, "Catacombs", "Grate", "Crawler"}
SOUNDS = {"Family": ("music_valdris_family", 1008000), "Abyss": ("sfx_amb_abyss_floor_01", 576000)}
PLAN = ROOT / "Content/Eidolon/Data/Dungeons/abyss_001_authored.json"


def verify(directory=SOURCE):
    manifest = json.loads((directory / "manifest.json").read_bytes())
    if manifest["schema"] != 1 or manifest["meshes"].keys() != MESHES or manifest["sounds"].keys() != SOUNDS.keys():
        raise ValueError("Incomplete First Descent package")
    if manifest["layout_sha256"] != sha256(PLAN.read_bytes()).hexdigest():
        raise ValueError("Regenerate the Catacombs from the current floor layout")
    for name, entry in manifest["meshes"].items():
        path = directory / f"SM_Descent_{name}.glb"
        data = path.read_bytes()
        if path.name != entry["file"] or sha256(data).hexdigest() != entry["sha256"]:
            raise ValueError(f"{name} checksum or path")
        doc = glb_document(data, path)
        mesh, = doc["meshes"]
        node, = doc["nodes"]
        if (node.get("mesh") != 0 or {"matrix","translation","rotation","scale"} & node.keys()
                or not doc["images"] or any("bufferView" not in img for img in doc["images"])):
            raise ValueError(f"{name} must be a single local mesh with embedded textures")
        primitives = mesh["primitives"]
        positions = [doc["accessors"][p["attributes"]["POSITION"]] for p in primitives]
        corners = [[fn(col) for col in zip(*(accessor[side] for accessor in positions))]
                   for fn, side in ((min,"min"), (max,"max"))]
        bounds = entry["bounds_cm"]
        if (not all(math.isfinite(x) for pt in (*corners,bounds["min"],bounds["max"]) for x in pt)
                or bounds_error(convert_bounds(corners, (3, -1, 2), 100), (bounds["min"],bounds["max"])) > .03):
            raise ValueError(f"{name} bounds")
        textured = [p for p in primitives if "normalTexture" in doc["materials"][p["material"]]]
        if not textured or len(textured) != entry["mapped"] or any(
                not {"TANGENT","TEXCOORD_0"} <= p["attributes"].keys() for p in textured):
            raise ValueError(f"{name} tangent or texture data")
        if sum(doc["accessors"][p["indices"]]["count"] for p in primitives) != entry["triangles"]*3:
            raise ValueError(f"{name} triangles")
    for name, (cue, frames) in SOUNDS.items():
        path = directory / (cue+".wav")
        entry = manifest["sounds"][name]
        if (entry["file"] != path.name or entry["cue_id"] != cue
                or sha256(path.read_bytes()).hexdigest() != entry["sha256"]):
            raise ValueError(f"{cue} checksum or path")
        with wave.open(str(path)) as take:
            if take.getparams()[:5] != (2,2,48000,frames,"NONE") or len(take.readframes(frames)) != 4*frames:
                raise ValueError(f"{cue} PCM")
    return manifest


def basis(roll, pitch, yaw, mirror):
    # Rows of Rz(yaw) Ry(-pitch) Rx(-roll) with a possible local X reflection.
    r,p,y = map(math.radians,(-roll,-pitch,yaw))
    a,b,c,d,e,f = math.cos(r),math.sin(r),math.cos(p),math.sin(p),math.cos(y),math.sin(y)
    rows = ((e*c*mirror,e*d*b-f*a,e*d*a+f*b),
            (f*c*mirror,f*d*b+e*a,f*d*a-e*b),(-d*mirror,c*b,c*a))
    return tuple(round(x+2*y+3*z) for x,y,z in rows)


def alignment(axes):
    for angles in product((0,90,-90,180), (0,90,-90), (0,90,-90,180), (1,-1)):
        if basis(*angles) == tuple(axes):
            return angles
    raise ValueError("Unrecognised glTF axes")


def prepare(unreal, names, sound):
    info = verify()
    library = unreal.EditorAssetLibrary
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    meshes, expected, observed = {}, {}, {}
    for name in names:
        entry = info["meshes"][name]
        mesh = import_asset(unreal, tools, library, SOURCE / entry["file"], f"{DEST}/{name}",
                            unreal.StaticMesh, entry["sha256"])
        slots = [slot.get_editor_property("material_interface") for slot in mesh.get_editor_property("static_materials")]
        if not slots or any(material is None or material.get_name() == "DefaultMaterial" for material in slots):
            raise RuntimeError(f"Unbound materials for {name}")
        meshes[name] = mesh
        bounds = mesh.get_bounding_box()
        observed[name] = [(v.x,v.y,v.z) for v in (bounds.min,bounds.max)]
        expected[name] = [entry["bounds_cm"][side] for side in ("min","max")]
    axes, scale = resolve_axes(expected, observed)
    roll, pitch, yaw, mirror = alignment(axes)
    audio = info["sounds"][sound]
    cue = import_asset(unreal, tools, library, SOURCE / audio["file"], f"{DEST}/Audio",
                       unreal.SoundWave, audio["sha256"])
    cue.set_editor_property("looping", sound == "Abyss")
    if not library.save_directory(DEST, only_if_is_dirty=True, recursive=True):
        raise RuntimeError("Could not save First Descent art assets")

    def place(spawn, name, tag, location, heading=0, hidden=False):
        actor = spawn(unreal.StaticMeshActor, tag, location)
        actor.set_editor_property("tags", [unreal.Name(tag)])
        component = actor.static_mesh_component
        component.set_mobility(unreal.ComponentMobility.MOVABLE if hidden or name == "Grate"
                               else unreal.ComponentMobility.STATIC)
        if not component.set_static_mesh(meshes[name]):
            raise RuntimeError(f"Unable to bind {tag}")
        component.set_collision_profile_name("NoCollision")
        actor.set_actor_scale3d(unreal.Vector(scale*mirror,scale,scale))
        actor.set_actor_rotation(unreal.Rotator(roll=roll,pitch=pitch,yaw=yaw+heading), False)
        actor.set_actor_hidden_in_game(hidden)
        return actor
    return place


if __name__ == "__main__":
    verify()
    print("Validated the First Descent bundle: eight GLBs and two stereo PCM cues.")
