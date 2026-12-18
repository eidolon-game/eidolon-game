"""Read-only check of already generated chapter maps in a fresh UE 5.6 commandlet.

Run after create_authored_campaign_maps.py. Do not run in a working editor
session: loading a map replaces the current world. No save or generation API.
"""
import json
from pathlib import Path
import sys

SCRIPTS = Path(__file__).resolve().parent
sys.path.insert(0, str(SCRIPTS))
import route_authoring as authoring


def inputs(project):
    """Resolve only approved chapter paths. Never open arbitrary manifest entries."""
    manifest = project / "Saved/EidolonAuthoredMaps.json"
    data = json.loads(manifest.read_text(encoding="utf-8"), object_pairs_hook=authoring.unique_keys)
    maps = data["maps"]
    if not isinstance(maps, list) or not all(isinstance(path, str) for path in maps):
        raise ValueError("Invalid authored package list")
    prefix = (authoring.rooms.MAP_FOLDER + "/CampaignChapter").casefold()
    chapters = [path for path in maps if path.casefold().startswith(prefix)]
    if chapters != list(authoring.packages()):
        raise ValueError("Expected each chapter 04–26 exactly once in generator order")
    files = {}
    for package in chapters:
        path = project / "Content" / (package.removeprefix("/Game/") + ".umap")
        if not path.is_file() or path.stat().st_size == 0:
            raise ValueError(f"Missing or empty chapter file {path}")
        files[package] = path
    return files


def inspect_level(ue, package, path):
    world = ue.EditorLoadingAndSavingUtils.load_map(path.as_posix())
    if not world or world.get_path_name().split(".", 1)[0] != package:
        raise ValueError(f"Cannot confirm the loaded world for {package}")
    settings = ue.GameplayStatics.get_actor_of_class(world, ue.WorldSettings)
    mode = settings.get_editor_property("default_game_mode") if settings else None
    if not mode or mode.get_path_name() != authoring.rooms.MODE:
        raise ValueError(f"{package}: wrong default game mode")
    actors = []
    # Like FindTaggedActor, obtain ALL actor classes. Filtering for TargetPoint
    # before collecting tags would hide duplicates on a sign or a light.
    for actor in ue.GameplayStatics.get_all_actors_of_class(world, ue.Actor):
        tags = [str(tag) for tag in actor.get_editor_property("tags")]
        if not any(tag.casefold().startswith("route_") for tag in tags):
            continue
        actors.append({
            "id": actor.get_path_name(),
            "class": authoring.TARGET if isinstance(actor, ue.TargetPoint) else actor.get_class().get_path_name(),
            "editor_only": actor.get_editor_property("is_editor_only_actor"),
            "tags": tags,
        })
    return {"package": package, "game_mode": mode.get_path_name(), "actors": actors}


def audit(ue, project):
    targets = authoring.contract()
    checked = []
    for package, path in inputs(project).items():
        observed = inspect_level(ue, package, path)
        checked.append(authoring.describe(authoring.check_scene(observed, targets)))
    return checked


if __name__ == "__main__":
    import unreal
    results = audit(unreal, SCRIPTS.parent)
    for line in results:
        unreal.log(line)
    unreal.log(f"EIDOLON_ROUTE_ACTORS_VERIFIED={len(results)}")
