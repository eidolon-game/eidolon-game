"""Validate a skinned GLB, then bind it explicitly for a Win64 rig test cook."""
import json
from hashlib import sha256
from pathlib import Path

from import_mine_borer import glb_document

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "ContentSource/FirstDescentRig"
FOLDER = "/Game/Eidolon/FirstDescent/Rig"


def verify_rig(directory=SOURCE):
    rig = json.loads((directory/"rig.json").read_bytes())
    master = json.loads((ROOT/"ContentSource/FirstDescent/manifest.json").read_bytes())["crawler_source_sha256"]
    src = directory/"SK_CrawlerStrike.glb"
    raw = src.read_bytes()
    if rig["master"] != master or rig["sha256"] != sha256(raw).hexdigest() or rig["scale"] != .34:
        raise ValueError("Wrong Crawler rig provenance or scale")
    doc = glb_document(raw, src)
    mesh, = doc["meshes"]
    skin, = doc["skins"]
    clip, = doc["animations"]
    joints = [doc["nodes"][i]["name"] for i in skin["joints"]]
    required = {"root","head","jaw_-1","jaw_1"} | {
        f"{bone}_{side}_{leg}" for bone in ("foot","upper","shin") for side in (-1,1) for leg in range(3)}
    if len(joints) != len(required) or set(joints) != required or sorted(joints) != rig["joints"]:
        raise ValueError("Unrecognized Crawler skeleton")
    if not any(node.get("skin")==0 and node.get("mesh")==0 for node in doc["nodes"]):
        raise ValueError("Unbound Crawler skeleton")
    tracks = {doc["nodes"][c["target"]["node"]]["name"] for c in clip["channels"]
              if c["target"]["path"] == "rotation" and
              doc["accessors"][clip["samplers"][c["sampler"]]["input"]]["count"] == 109}
    if not {"head","jaw_-1","jaw_1"} <= tracks:
        raise ValueError("Missing Crawler strike curves")
    if (rig["fps"],rig["first"],rig["impact"],rig["last"],rig["impact_seconds"]) != (60,1,34,109,.55):
        raise ValueError("Unexpected Crawler timing")
    for sampler in clip["samplers"]:
        timing = doc["accessors"][sampler["input"]]
        if timing["min"] != [0] or not 1.79999 <= timing["max"][0] <= 1.80001:
            raise ValueError("Attack must start at zero and last 1.8 seconds")
    mapped = 0
    for p in mesh["primitives"]:
        if not {"JOINTS_0","WEIGHTS_0"} <= p["attributes"].keys():
            raise ValueError("Unweighted Crawler primitive")
        if "normalTexture" in doc["materials"][p["material"]]:
            if not {"TEXCOORD_0","TANGENT"} <= p["attributes"].keys():
                raise ValueError("Crawler normal map missing UVs or tangents")
            mapped += 1
    if mapped != 11 or mapped != rig["mapped_primitives"]:
        raise ValueError("Crawler material coverage changed")
    return rig


def import_rig(unreal):
    report = verify_rig()
    library = unreal.EditorAssetLibrary
    if library.does_directory_exist(FOLDER):
        raise RuntimeError("Use a fresh checkout for rig import. Existing Rig folder is never replaced.")
    task = unreal.AssetImportTask()
    for key,value in (("filename",str(SOURCE/"SK_CrawlerStrike.glb")),("destination_path",FOLDER),
                      ("automated",True),("replace_existing",False),("save",False)):
        task.set_editor_property(key,value)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    imported = task.get_objects()
    mesh, = [obj for obj in imported if isinstance(obj,unreal.SkeletalMesh)]
    clip, = [obj for obj in imported if isinstance(obj,unreal.AnimSequence)]
    skeleton = mesh.get_editor_property("skeleton")
    if not skeleton or clip.get_editor_property("skeleton") != skeleton:
        raise RuntimeError("No common imported Crawler skeleton")
    if not 1.79 <= clip.get_editor_property("sequence_length") <= 1.81:
        raise RuntimeError("Incorrect Crawler animation length")
    slots = [s.get_editor_property("material_interface") for s in mesh.get_editor_property("materials")]
    if not slots or any(not m or m.get_name()=="DefaultMaterial" for m in slots):
        raise RuntimeError("Crawler skeletal materials missing")
    for asset, key in ((mesh,"SK_CrawlerStrike"), (clip,"A_CrawlerStrike")):
        current = asset.get_path_name().split(".")[0]
        destination = f"{FOLDER}/{key}"
        if current != destination and not library.rename_asset(current,destination):
            raise RuntimeError(f"Could not name imported asset {key}")
        library.set_metadata_tag(asset,"EidolonSourceSHA",report["sha256"])
    if not library.save_directory(FOLDER,only_if_is_dirty=True,recursive=True):
        raise RuntimeError("Could not save Crawler rig")
    unreal.log("EIDOLON imported Crawler skeleton and strike " + report["sha256"])
