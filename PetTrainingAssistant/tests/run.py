"""Run production regressions and public DLL callbacks without starting the game."""
from pathlib import Path
import argparse
import hashlib
import json
import os
import shutil
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / "PetTrainingAssistant/out/tests"


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def inputs():
    return {
        p.relative_to(ROOT).as_posix(): digest(p)
        for top in (ROOT / "PetTrainingAssistant", ROOT / "Cabbird-1.2.0/include")
        for p in top.rglob("*")
        if p.is_file() and p.suffix in {".c", ".h", ".json", ".py"}
        and "out" not in p.relative_to(top).parts
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--dll", type=Path, help="Verify this installed DLL instead of the build output")
    args = parser.parse_args()
    gcc = shutil.which("gcc")
    if not gcc:
        raise SystemExit("Installed MinGW gcc was not found")
    dll = (args.dll or ROOT / "PetTrainingAssistant/out/PetTrainingAssistant/plugin.dll").resolve(strict=True)
    OUT.mkdir(parents=True, exist_ok=True)
    before = inputs()
    dll_before = digest(dll)
    env = dict(os.environ, PT_TEST_DLL=str(dll))
    commands = []
    for name in ("policy", "usability", "reminders"):
        exe = OUT / f"test_{name}.exe"
        for command in (
            [gcc, "-std=c11", "-O2", "-Wall", "-Wextra", "-Werror", "-I", str(ROOT / "Cabbird-1.2.0/include"),
             str(ROOT / f"PetTrainingAssistant/tests/test_{name}.c"), "-o", str(exe), "-lkernel32", "-lmsvcrt"],
            [str(exe)],
        ):
            result = subprocess.run(command, cwd=ROOT, env=env, capture_output=True, text=True, errors="replace", timeout=45)
            commands.append({"command": command, "exit_code": result.returncode, "stdout": result.stdout, "stderr": result.stderr})
            print(result.stdout, end="", flush=True)
            print(result.stderr, end="", file=sys.stderr, flush=True)
            if result.returncode:
                (OUT / "result.json").write_text(json.dumps({"status": "failed", "commands": commands}, ensure_ascii=False, indent=2), encoding="utf-8")
                raise SystemExit(result.returncode)
    assert before == inputs(), "Regression inputs changed while checks ran"
    assert dll_before == digest(dll), "DLL changed while checks ran"
    result = {"status": "passed", "groups": 3, "dll": str(dll), "dll_sha256": dll_before,
              "inputs": before, "inputs_unchanged": True, "commands": commands}
    (OUT / "result.json").write_text(json.dumps(result, ensure_ascii=False, indent=2), encoding="utf-8")
    print(f"PASS: 3 regression groups; {len(before)} inputs unchanged; public DLL callbacks verified")


if __name__ == "__main__":
    main()
