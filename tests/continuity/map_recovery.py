"""Verify checkpoint safety across chapter and Stair travel with one missing package."""
import argparse
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

import optional_reentry
import run


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--sanitize", action="store_true")
    args = cli.parse_args()
    body = optional_reentry.probe(None)
    room = run.read(run.HERE / "optional_reentry.h")
    head, include, tail = body.rpartition('#include "optional_reentry.h"')
    if not include or tail.strip():
        raise ValueError("Check the standalone fixture boundaries")
    with TemporaryDirectory() as tmp:
        cpp = Path(tmp) / "map_recovery.cpp"
        exe = cpp.with_suffix("")
        cpp.write_text(head + room[:room.index("void ChooseIris()")] + '\n#include "map_recovery.h"',
                       encoding="utf-8")
        flags = ["-fsanitize=address,undefined", "-fno-sanitize-recover=all", "-g"] if args.sanitize else []
        subprocess.run(["c++", "-std=c++17", "-Wall", "-Wextra", "-Werror", "-pedantic", *flags,
                        "-I", str(run.HERE), "-I", str(run.SRC), str(cpp), "-o", str(exe)], check=True)
        subprocess.run([str(exe)], check=True)
