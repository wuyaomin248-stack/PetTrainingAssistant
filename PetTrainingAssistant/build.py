"""Build a standalone public C ABI plugin with the installed MinGW toolchain."""
from pathlib import Path
import ctypes
import hashlib
import json
import re
import shutil
import subprocess
import pefile

ROOT = Path(__file__).resolve().parent
OUT = ROOT / "out/PetTrainingAssistant"
SDK = ROOT.parent / "Cabbird-1.2.0/include"


def build():
    compiler = shutil.which("gcc")
    if not compiler:
        raise SystemExit("Installed MinGW gcc was not found")
    OUT.mkdir(parents=True, exist_ok=True)
    subprocess.run([
        compiler, "-std=c11", "-O2", "-Wall", "-Wextra", "-Werror", "-shared",
        "-nostartfiles", "-Wl,--entry,0,--no-insert-timestamp,--image-base,0x1c0000000",
        "-static-libgcc", "-I", str(SDK), str(ROOT / "plugin.c"),
        "-o", str(OUT / "plugin.dll"), "-lkernel32", "-lmsvcrt",
    ], check=True)
    shutil.copy2(ROOT / "manifest.json", OUT / "manifest.json")
    shutil.copytree(ROOT / "locales", OUT / "locales", dirs_exist_ok=True)
    manifest = json.loads((OUT / "manifest.json").read_text(encoding="utf-8"))
    assert manifest["id"] == "local.pet-training-assistant"
    assert "ui-overlay" in manifest["capabilities"], "Hidden-window reminder drawing needs ui-overlay"
    assert {s["id"] for s in manifest["services"]} == {
        "cabbird.core", "cabbird.ui", "cabbird.window", "cabbird.unity.il2cpp",
        "cabbird.localization", "cabbird.config", "cabbird.json", "cabbird.scheduler", "cabbird.notifications",
    }
    with pefile.PE(str(OUT / "plugin.dll")) as pe:
        assert pe.FILE_HEADER.Machine == 0x8664
        assert pe.OPTIONAL_HEADER.AddressOfEntryPoint == 0
        assert pe.OPTIONAL_HEADER.DATA_DIRECTORY[9].VirtualAddress == 0, "Static TLS"
        assert [s.name for s in pe.DIRECTORY_ENTRY_EXPORT.symbols] == [b"CabbirdPluginEntryV1"]
        for dependency in pe.DIRECTORY_ENTRY_IMPORT:
            name = dependency.dll.decode()
            assert name.lower() in {"kernel32.dll", "msvcrt.dll"} or name.lower().startswith("api-ms-win-crt-")
            dll = ctypes.WinDLL(name, winmode=0x800)
            for entry in dependency.imports:
                assert entry.name
                getattr(dll, entry.name.decode())
    source = (ROOT / "plugin.c").read_text(encoding="utf-8")
    assert not re.search(r"[\u4e00-\u9fff]", source), "Chinese native string literal"
    locale = json.loads((OUT / "locales/zh-CN.json").read_text(encoding="utf-8"))["messages"]
    for key, value in locale.items():
        assert value and "。" not in value and re.fullmatch(r"[a-z0-9_.-]+", key)
        assert not re.search(r"(?<!\{)\{(?![0-7]\}|\{)|(?<![0-7{])\}(?!\})", value), key
    used = dict(re.findall(r'(?:tr|label|action)\(c,"([a-z]+\.[a-z.]+)","([^"\n]+)"', source))
    used.update(dict(re.findall(r'tr\(c,"([a-z]+\.[a-z.]+)",NULL,0', source)))
    assert used.keys() <= locale.keys(), used.keys() - locale.keys()
    for key, fallback in used.items():
        assert set(re.findall(r"\{[0-7]\}", fallback)) == set(re.findall(r"\{[0-7]\}", locale[key])), key
    assert "c->core->write_memory" not in source and "set_field(" not in source
    result = {
        "package": str(OUT), "version": manifest["version"],
        "sha256": hashlib.sha256((OUT / "plugin.dll").read_bytes()).hexdigest(),
        "bytes": (OUT / "plugin.dll").stat().st_size,
        "strict_compile": "passed", "pe_and_imports": "passed",
        "localization": f"{len(used)} keys passed", "public_abi_services": "passed",
    }
    print(json.dumps(result, ensure_ascii=False, indent=2))
    return result


if __name__ == "__main__":
    build()
