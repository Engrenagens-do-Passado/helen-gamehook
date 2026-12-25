#!/usr/bin/env python3
"""Prepare a fresh HelenHook overlay from a live-only candidate and explicitly approved Proton binaries."""
import argparse
import hashlib
import hmac
import json
from pathlib import Path
import shutil


def stage(candidate, binaries, worker, expected, output):
    """Keep the original candidate and Steam tree untouched. Never inherit Windows installation receipts."""
    if output.exists() or output.is_symlink():
        raise FileExistsError("Use a fresh staging directory")
    source = candidate / "helengamehook"
    if not source.is_dir() or source.is_symlink() or any(path.is_symlink() for path in source.rglob("*")):
        raise ValueError("Expected a self-contained HelenHook candidate")
    if output.resolve().is_relative_to(source.resolve()):
        raise ValueError("Cannot stage inside the input package")
    profiles = sorted((source / "config/live-profiles").glob("*.json"))
    if not profiles or any(path.name.endswith(".installation.json") for path in profiles):
        raise ValueError("Use uninstalled live profiles")
    if (source / "config/startup-profiles").exists():
        raise ValueError("Startup profiles require the Windows host")
    if worker.is_symlink() or not worker.is_file() or not 0 < worker.stat().st_size <= 64 * 1024 * 1024:
        raise ValueError("Invalid worker image")
    image = worker.read_bytes()
    digest = hashlib.sha256(image).hexdigest().upper()
    if not hmac.compare_digest(digest, expected.upper()):
        raise ValueError("Unapproved worker digest")
    documents = {}
    for path in profiles:
        profile = json.loads(path.read_text(encoding="utf-8-sig"))
        if profile["id"] + ".json" != path.name or profile["worker"] != "script-runtime/HelenLiveWorker.exe":
            raise ValueError(f"Unexpected live profile {path.name}")
        profile.update(worker="script-runtime/HelenLiveWorker", workerSha256=digest,
                       containerName="HelenHook.Proton.Bubblewrap")
        documents[path.name] = profile
    for name in ("HelenGameHook.dll", "dinput8.dll"):
        if not (binaries / name).is_file():
            raise FileNotFoundError(name)
    output.mkdir()
    hook = output / "helengamehook"
    shutil.copytree(source / "packs", hook / "packs")
    (hook / "config/live-profiles").mkdir(parents=True)
    shutil.copyfile(source / "config/packs.json", hook / "config/packs.json")
    runtime = source / "config/runtime.json"
    if runtime.is_file():
        shutil.copyfile(runtime, hook / "config/runtime.json")
    for name, profile in documents.items():
        (hook / "config/live-profiles" / name).write_text(json.dumps(profile, indent=2) + "\n", encoding="utf-8")
    (hook / "script-runtime").mkdir()
    native = hook / "script-runtime/HelenLiveWorker"
    native.write_bytes(image)
    native.chmod(0o500)
    for name in ("HelenGameHook.dll", "dinput8.dll"):
        shutil.copyfile(binaries / name, output / name)
    shutil.copyfile(Path(__file__).with_name("proton_launch.py"), output / "proton_launch.py")


def main():
    """Require an independently approved digest and explicit input and staging roots."""
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("candidate", "binaries", "worker", "output"):
        parser.add_argument("--" + name, required=True, type=Path)
    parser.add_argument("--sha256", required=True)
    args = parser.parse_args()
    stage(args.candidate, args.binaries, args.worker, args.sha256, args.output)


if __name__ == "__main__":
    main()
