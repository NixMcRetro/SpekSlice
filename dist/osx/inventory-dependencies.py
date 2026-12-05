#!/usr/bin/env python3
"""Read-only ARM64 Mach-O dependency inventory; not redistribution approval."""
import hashlib
import json
import os
from pathlib import Path
import platform
import re
import subprocess
import sys

LOADS = {"LC_LOAD_DYLIB", "LC_LOAD_WEAK_DYLIB", "LC_REEXPORT_DYLIB",
         "LC_LOAD_UPWARD_DYLIB", "LC_LAZY_LOAD_DYLIB"}

def run(*args):
    try:
        return subprocess.check_output(args, text=True, stderr=subprocess.STDOUT).strip()
    except subprocess.CalledProcessError as exc:
        raise RuntimeError(f"Command failed ({exc.returncode}): {args!r}\n{exc.output}") from exc

def parse_commands(raw):
    result = {"loads": [], "rpaths": [], "id": None, "minos": None, "platform": None}
    cmd = None
    for line in raw.splitlines():
        line = line.strip()
        if line.startswith("cmd "):
            cmd = line.split()[1]
        elif cmd in LOADS | {"LC_ID_DYLIB", "LC_RPATH"}:
            match = re.fullmatch(r"(?:name|path) (.+) \(offset \d+\)", line)
            if match:
                value = match.group(1)
                if cmd in LOADS:
                    result["loads"].append({"command": cmd, "name": value})
                elif cmd == "LC_RPATH":
                    result["rpaths"].append(value)
                else:
                    result["id"] = value
        elif cmd == "LC_BUILD_VERSION":
            if line.startswith("minos "):
                result["minos"] = line.split()[1]
            elif line.startswith("platform "):
                result["platform"] = line.split()[1]
        elif cmd == "LC_VERSION_MIN_MACOSX" and line.startswith("version "):
            result["minos"] = line.split()[1]
            result["platform"] = "macOS"
    return result

def system_path(name):
    return name.startswith(("/usr/lib/", "/System/Library/"))

def expand(name, loader, executable):
    for token, directory in (("@loader_path", loader.parent),
                             ("@executable_path", executable.parent)):
        if name == token:
            return str(directory)
        if name.startswith(token + "/"):
            return str(directory / name[len(token)+1:])
    return name

def resolve(name, loader, executable, rpaths):
    value = expand(name, loader, executable)
    if value.startswith("@rpath/"):
        candidates = [str(Path(p) / value[7:]) for p in rpaths
                      if p.startswith("/")]
    elif value.startswith("/"):
        candidates = [value]
    else:
        return "unresolved", []
    found = []
    for candidate in candidates:
        candidate = os.path.normpath(candidate)
        if system_path(candidate):
            resolved = os.path.normpath(candidate)
        elif Path(candidate).is_file():
            resolved = str(Path(candidate).resolve(strict=True))
        else:
            continue
        if resolved not in found:
            found.append(resolved)
    if len(found) != 1:
        return ("ambiguous" if found else "unresolved"), found
    return ("system" if system_path(found[0]) else "external"), found

def digest(path):
    h = hashlib.sha256()
    with path.open("rb") as f:
        for block in iter(lambda: f.read(1024*1024), b""):
            h.update(block)
    return h.hexdigest()

def version_key(v):
    return tuple(int(x) for x in v.split("."))

def inventory(executable):
    queue = [(executable, ())]
    seen = set()
    images = {}
    edges = []
    problems = []
    while queue:
        path, inherited = queue.pop(0)
        path = path.resolve(strict=True)
        key = (str(path), inherited)
        if key in seen:
            continue
        seen.add(key)
        if len(seen) > 10000:
            raise RuntimeError("dependency context limit exceeded")
        if str(path) not in images:
            run("/usr/bin/lipo", str(path), "-verify_arch", "arm64")
            data = parse_commands(run("/usr/bin/otool", "-arch", "arm64", "-l", str(path)))
            if not data["minos"] or not data["loads"]:
                problems.append({"image": str(path), "reason": "missing minimum OS or load commands"})
            data.update(path=str(path), sha256=digest(path),
                        architectures=run("/usr/bin/lipo", str(path), "-archs"))
            images[str(path)] = data
        data = images[str(path)]
        # Use the current image's runpaths before inherited runpaths; do not
        # silently choose between distinct matching files.
        local = tuple(os.path.normpath(expand(p, path, executable))
                      for p in data["rpaths"])
        search = tuple(dict.fromkeys(local + inherited))
        for load in data["loads"]:
            status, candidates = resolve(load["name"], path, executable, search)
            edge = dict(load, loader=str(path), status=status, candidates=candidates)
            if edge not in edges:
                edges.append(edge)
            if status == "external":
                queue.append((Path(candidates[0]), search))
            elif status != "system":
                problems.append(edge)
    minos = max((x["minos"] for x in images.values() if x["minos"]),
                key=version_key, default=None)
    return {"executable": str(executable), "images": list(images.values()),
            "edges": edges, "problems": problems, "maximum_observed_minos": minos}

def self_test():
    fixture = """Load command 0
      cmd LC_BUILD_VERSION
 platform MACOS
    minos 14.0
Load command 1
      cmd LC_ID_DYLIB
     name @rpath/libtest.dylib (offset 24)
Load command 2
      cmd LC_LOAD_WEAK_DYLIB
     name /usr/lib/libSystem.B.dylib (offset 24)
Load command 3
      cmd LC_REEXPORT_DYLIB
     name @loader_path/lib with space.dylib (offset 24)
Load command 4
      cmd LC_RPATH
     path @executable_path/../Frameworks (offset 12)"""
    p = parse_commands(fixture)
    assert p["minos"] == "14.0" and p["platform"] == "MACOS"
    assert p["id"] == "@rpath/libtest.dylib"
    assert len(p["loads"]) == 2 and p["loads"][1]["name"] == "@loader_path/lib with space.dylib"
    assert p["rpaths"] == ["@executable_path/../Frameworks"]
    import tempfile
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        loader = root / "bin" / "app"
        a, b = root / "a", root / "b"
        a.mkdir()
        b.mkdir()
        (a / "lib.dylib").touch()
        assert resolve("@rpath/lib.dylib", loader, loader, (str(a),))[0] == "external"
        assert resolve("@rpath/missing", loader, loader, (str(a),))[0] == "unresolved"
        (b / "lib.dylib").touch()
        assert resolve("@rpath/lib.dylib", loader, loader, (str(a), str(b)))[0] == "ambiguous"
        assert resolve("/usr/lib/libSystem.B.dylib", loader, loader, ())[0] == "system"
        assert resolve("/usr/lib/../../nonexistent-test.dylib", loader, loader, ())[0] == "unresolved"
    print("DEPENDENCY INVENTORY SELF-TEST: PASS")

def main():
    if sys.argv[1:] == ["--self-test"]:
        self_test()
        return 0
    if len(sys.argv) != 2 or platform.system() != "Darwin" or platform.machine() != "arm64":
        raise SystemExit("Usage on native Apple Silicon: inventory-dependencies.py EXECUTABLE")
    executable = Path(sys.argv[1]).resolve(strict=True)
    data = inventory(executable)
    data["host"] = run("/usr/bin/sw_vers")
    data["scope"] = "Static load commands only; runtime-loaded libraries, resources, licence and clean-Mac validation remain pending."
    print(json.dumps(data, indent=2, ensure_ascii=False))
    print("DEPENDENCY INVENTORY: " + ("INCOMPLETE" if data["problems"] else "PASS"),
          file=sys.stderr)
    return 2 if data["problems"] else 0

if __name__ == "__main__":
    sys.exit(main())
