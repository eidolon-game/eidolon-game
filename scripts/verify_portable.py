"""Run the same offline checks locally and in CI. No Unreal engine required."""
from pathlib import Path
import os
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]


def run(*command):
    print("+", *command, flush=True)
    subprocess.run(command, cwd=ROOT, check=True)


def main():
    if not __debug__:
        sys.exit("Disable PYTHONOPTIMIZE and -O. Source validation uses assertions.")
    compiler = os.environ.get("CXX", "c++")
    run(compiler, "--version")
    for script, args in (("validate_source", []), ("create_authored_campaign_maps", ["--validate"]),
                         ("import_mine_borer", ["--validate"])):
        run(sys.executable, "-B", f"scripts/{script}.py", *args)
    run(sys.executable, "-B", "-m", "unittest", "discover", "-s", "tests", "-v")
    tests = sorted(ROOT.glob("tests/*.cpp"))
    required = {"campaign_route", "campaign_motion", "first_descent_policy", "first_descent_scene", "first_descent_interaction_range", "abyss_progression", "world_access"}
    missing = required.difference(t.stem for t in tests)
    if missing:
        sys.exit(f"Missing required standalone tests: {sorted(missing)}")
    with tempfile.TemporaryDirectory(prefix="eidolon-") as work:
        for source in tests:
            binary = Path(work) / (source.stem + (".exe" if os.name == "nt" else ""))
            run(compiler, "-std=c++17", "-Wall", "-Wextra", "-Werror", "-pedantic",
                source.relative_to(ROOT), "-o", binary)
            run(binary)
    print(f"PASS: source, layouts, import inputs and {len(tests)} C++17 suites. Unreal not run.")


if __name__ == "__main__":
    main()
