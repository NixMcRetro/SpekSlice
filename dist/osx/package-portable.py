#!/usr/bin/env python3
"""Stage a private development bundle, never a redistribution approval."""
import ctypes
import importlib.util
import json
import os
from pathlib import Path
import shlex
import shutil
import subprocess
import sys
import tempfile

HERE = Path(__file__).resolve().parent
spec = importlib.util.spec_from_file_location("inventory", HERE / "inventory-dependencies.py")
inv = importlib.util.module_from_spec(spec)
spec.loader.exec_module(inv)

def require(condition, message):
    if not condition:
        raise RuntimeError(message)

def save(path, data):
    with path.open("x", encoding="utf-8") as f:
        json.dump(data, f, indent=2, ensure_ascii=False)
        f.write("\n")

def tree_hashes(root):
    result = {}
    for p in sorted(root.rglob("*")):
        require(not p.is_symlink(), f"Unexpected bundle symlink: {p}")
        if p.is_file():
            result[str(p.relative_to(root))] = inv.digest(p)
    return result

def plan(data, executable, cellar):
    require(not data["problems"], "Unresolved source dependency")
    images = {i["path"]: i for i in data["images"]}
    names = {}
    used = set()
    for source, image in images.items():
        if source == str(executable):
            continue
        path = Path(source)
        require(path.is_relative_to(cellar) and path.suffix == ".dylib",
                f"Unreviewed library location/type: {source}")
        require(image["id"] and image["minos"], f"Missing library metadata: {source}")
        name = Path(image["id"]).name
        require(name.endswith(".dylib") and name not in used,
                f"Invalid or colliding install name: {name}")
        names[source] = name
        used.add(name)
    rewrites = {}
    for e in data["edges"]:
        if e["status"] == "system":
            require(inv.system_path(e["name"]), f"Non-absolute system load: {e}")
            continue
        require(e["status"] == "external" and len(e["candidates"]) == 1,
                f"Unresolved load edge: {e}")
        source = e["candidates"][0]
        require(source in names and e["loader"] in images, f"Unexpected edge: {e}")
        prefix = "@loader_path/../Frameworks/" if e["loader"] == str(executable) else "@loader_path/"
        old, new = e["name"], prefix + names[source]
        changes = rewrites.setdefault(e["loader"], {})
        require(changes.get(old, new) == new, f"Context-dependent load: {old}")
        changes[old] = new
    return images, names, rewrites

def ffmpeg_evidence(images):
    out = {}
    for source, image in images.items():
        path = Path(source)
        for component in ("avformat", "avcodec", "avutil"):
            if path.name.startswith("lib" + component + "."):
                library = ctypes.CDLL(source)
                evidence = {}
                for kind in ("configuration", "license"):
                    fn = getattr(library, component + "_" + kind)
                    fn.restype = ctypes.c_char_p
                    evidence[kind] = fn().decode()
                require("--enable-nonfree" not in shlex.split(evidence["configuration"]),
                        f"Non-free FFmpeg configuration: {source}")
                require("nonfree" not in evidence["license"].lower().replace("-", ""),
                        f"Non-free FFmpeg licence: {source}")
                out[component] = evidence
    require(set(out) == {"avformat", "avcodec", "avutil"}, "Missing FFmpeg evidence")
    return out

def verify_bundle(app, expected_names):
    executable = app / "Contents/MacOS/SpekSlice"
    frameworks = app / "Contents/Frameworks"
    data = inv.inventory(executable)
    require(not data["problems"], "Staged dependency closure incomplete")
    actual = {i["path"] for i in data["images"]}
    expected = {str(executable)} | {str(frameworks / n) for n in expected_names}
    require(actual == expected, "Staged closure differs from planned closure")
    for image in data["images"]:
        require(not image["rpaths"], f"Unexpected runpath: {image['path']}")
    for edge in data["edges"]:
        if edge["status"] == "system":
            require(inv.system_path(edge["name"]), "Unexpected system load")
        else:
            require(edge["status"] == "external" and edge["name"].startswith("@loader_path/")
                    and len(edge["candidates"]) == 1
                    and Path(edge["candidates"][0]).parent == frameworks,
                    f"External dependency escaped bundle: {edge}")
    return data

def main():
    require(len(sys.argv) == 2, "Usage: package-portable.py LOCAL-SPEKSLICE.APP")
    require(sys.platform == "darwin" and os.uname().machine == "arm64", "Native ARM64 only")
    source = Path(sys.argv[1]).resolve(strict=True)
    require(source.name == "SpekSlice.app" and source.is_dir(), "Expected local SpekSlice.app")
    executable = source / "Contents/MacOS/SpekSlice"
    require(executable.is_file(), "Missing executable")
    inv.run("/usr/bin/codesign", "--verify", "--strict", str(source))
    before = tree_hashes(source)
    data = inv.inventory(executable)
    cellar = Path(inv.run("brew", "--cellar")).resolve(strict=True)
    images, names, rewrites = plan(data, executable, cellar)
    require(names, "Expected Homebrew-linked development input")
    work = Path(tempfile.mkdtemp(prefix="SpekSlice-private-portable.", dir=source.parent)).resolve()
    print(f"Private staging directory: {work}", flush=True)
    save(work / "Source-Inventory.json", data)
    # Capture evidence from the actual linked libraries, not merely the ffmpeg CLI.
    evidence = ffmpeg_evidence(images)
    save(work / "FFmpeg-Configuration.json", evidence)
    receipts = {}
    for source_path in names:
        parts = Path(source_path).relative_to(cellar).parts
        require(len(parts) >= 3, "Invalid Cellar path")
        formula, version = parts[:2]
        key = f"{formula}/{version}"
        if key not in receipts:
            receipt = cellar / formula / version / "INSTALL_RECEIPT.json"
            require(receipt.is_file(), f"Missing receipt: {receipt}")
            receipts[key] = json.loads(receipt.read_text())
    save(work / "Homebrew-Receipts.json", receipts)
    formulas = sorted({key.split("/")[0] for key in receipts})
    (work / "Homebrew-Formula-Info.json").write_text(inv.run("brew", "info", "--json=v2", *formulas) + "\n")
    print("PRIVATE STAGING ONLY; source, licence and distribution review incomplete", flush=True)
    app = work / "SpekSlice.app"
    shutil.copytree(source, app)
    frameworks = app / "Contents/Frameworks"
    frameworks.mkdir()
    targets = {str(executable): app / "Contents/MacOS/SpekSlice"}
    for src, name in names.items():
        dest = frameworks / name
        require(not dest.exists(), f"Library collision: {dest}")
        shutil.copy2(src, dest)
        require(inv.digest(dest) == images[src]["sha256"], f"Copy hash mismatch: {src}")
        targets[src] = dest
    for src, dest in targets.items():
        # Copies may inherit read-only modes from Homebrew.
        dest.chmod(dest.stat().st_mode | 0o200)
        args = []
        if src in names:
            args.extend(["-id", "@rpath/" + names[src]])
        for old, new in rewrites.get(src, {}).items():
            if old != new:
                args.extend(["-change", old, new])
        for path in dict.fromkeys(images[src]["rpaths"]):
            args.extend(["-delete_rpath", path])
        if args:
            inv.run("/usr/bin/install_name_tool", *args, str(dest))
    minimum = data["maximum_observed_minos"]
    inv.run("/usr/bin/plutil", "-replace", "LSMinimumSystemVersion", "-string",
            minimum, str(app / "Contents/Info.plist"))
    for dest in sorted(frameworks.iterdir()):
        inv.run("/usr/bin/codesign", "--force", "--sign", "-", str(dest))
        inv.run("/usr/bin/codesign", "--verify", "--strict", str(dest))
    inv.run("/usr/bin/codesign", "--force", "--sign", "-", str(app))
    inv.run("/usr/bin/codesign", "--verify", "--deep", "--strict", str(app))
    verify_bundle(app, set(names.values()))
    # Move only our newly created copy to a different path with spaces.
    relocated = work / "Relocated Private Test"
    relocated.mkdir()
    app = app.rename(relocated / app.name)
    final = verify_bundle(app, set(names.values()))
    save(work / "Portable-Inventory.json", final)
    inv.run("/usr/bin/codesign", "--verify", "--deep", "--strict", str(app))
    env = {k: v for k, v in os.environ.items() if not k.startswith("DYLD_")}
    env["PATH"] = "/usr/bin:/bin:/usr/sbin:/sbin"
    binary = app / "Contents/MacOS/SpekSlice"
    version = subprocess.check_output([str(binary), "--version"], env=env, text=True).strip()
    require(version == "SpekSlice version 0.1.0-alpha", f"Unexpected version: {version}")
    subprocess.run([sys.executable, str(HERE / "test-export.py"), str(binary)], env=env, check=True)
    require(tree_hashes(source) == before, "Original local bundle changed")
    for src in names:
        require(inv.digest(Path(src)) == images[src]["sha256"], f"Original library changed: {src}")
    print(f"PRIVATE PORTABLE BUNDLE: PASS ({len(names)} libraries, minimum OS {minimum})")
    print(f"Private app: {app}")
    print("Relocated static closure and CLI tested on build host; not a clean-Mac or public release.")

if __name__ == "__main__":
    main()
