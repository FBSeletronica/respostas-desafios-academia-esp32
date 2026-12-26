#!/usr/bin/env python3
"""Copies the last build to the server folder and updates the list of updates.

Run it after "idf.py build". It creates in the server folder:
  firmware-<version>.bin          full firmware
  delta-<old>-to-<version>.bin    difference from each older firmware (needs detools)
  files-<version>.bin             SPIFFS partition
  catalog.json                    list read by the board
"""
import hashlib
import io
import json
import re
import shutil
import sys
from pathlib import Path

PROJECT = Path(__file__).resolve().parent.parent
BUILD = PROJECT / "build"
SERVER = PROJECT / "server"

PATCH_MAGIC = 0xFCCDDE10
PATCH_HEADER_SIZE = 64


def version_key(version):
    """Sorts 1.10.0 after 1.9.0."""
    return [(int(part), "") if part.isdigit() else (0, part) for part in re.split(r"[.-]", version)]


def firmware_digest(image, name):
    """ESP-IDF adds the SHA-256 of the firmware to its end. The board uses it to check the patch."""
    digest = image[-32:]
    if hashlib.sha256(image[:-32]).digest() != digest:
        sys.exit(f"{name}: invalid firmware image")
    return digest


def create_delta(detools, old_path, new_path, delta_path):
    old, new = old_path.read_bytes(), new_path.read_bytes()
    patch = io.BytesIO()
    detools.create_patch(io.BytesIO(old), io.BytesIO(new), patch, compression="heatshrink")

    # Check the patch before publishing it
    result = io.BytesIO()
    patch.seek(0)
    detools.apply_patch(io.BytesIO(old), patch, result)
    if result.getvalue() != new:
        sys.exit(f"{delta_path.name}: the patch does not create the new firmware")

    header = PATCH_MAGIC.to_bytes(4, "little") + firmware_digest(old, old_path.name)
    delta_path.write_bytes(header.ljust(PATCH_HEADER_SIZE, b"\0") + patch.getvalue())
    print(f"{delta_path.name}: {delta_path.stat().st_size // 1024} KB")


def versions(prefix):
    files = {path.stem[len(prefix):]: path for path in SERVER.glob(f"{prefix}*.bin")}
    return sorted(files.items(), key=lambda item: version_key(item[0]), reverse=True)


def publish_firmware():
    description = json.loads((BUILD / "project_description.json").read_text(encoding="utf-8"))
    version = description["project_version"]
    source = BUILD / description["app_bin"]
    target = SERVER / f"firmware-{version}.bin"
    firmware_digest(source.read_bytes(), source.name)

    changed = not target.exists() or target.read_bytes() != source.read_bytes()
    if changed:
        if target.exists():
            print(f"Warning: firmware {version} was already published and is different. "
                  "Change PROJECT_VER in CMakeLists.txt for each update.")
            for delta in [*SERVER.glob(f"delta-{version}-to-*.bin"), *SERVER.glob(f"delta-*-to-{version}.bin")]:
                delta.unlink()
        shutil.copyfile(source, target)
    print(f"{target.name}: {target.stat().st_size // 1024} KB")

    try:
        import detools
    except ImportError:
        print("Delta OTA not created. Install the tool: pip install -r tools/requirements.txt")
        return
    for old_version, old_path in versions("firmware-"):
        delta_path = SERVER / f"delta-{old_version}-to-{version}.bin"
        if version_key(old_version) < version_key(version) and not delta_path.exists():
            create_delta(detools, old_path, target, delta_path)


def publish_files():
    version = (PROJECT / "data" / "version.txt").read_text(encoding="utf-8").strip()
    target = SERVER / f"files-{version}.bin"
    shutil.copyfile(BUILD / "storage.bin", target)
    print(f"{target.name}: {target.stat().st_size // 1024} KB")


def write_catalog():
    updates = [{"type": "firmware", "version": version, "file": path.name}
               for version, path in versions("firmware-")]
    for name, path in versions("delta-"):
        old_version, version = name.split("-to-")
        updates.append({"type": "delta", "from": old_version, "version": version, "file": path.name})
    updates += [{"type": "files", "version": version, "file": path.name,
                 "sha256": hashlib.sha256(path.read_bytes()).hexdigest()}
                for version, path in versions("files-")]
    (SERVER / "catalog.json").write_text(json.dumps({"updates": updates}, indent=2) + "\n", encoding="utf-8")
    print(f"catalog.json: {len(updates)} updates")


def main():
    if not (BUILD / "project_description.json").exists():
        sys.exit('Run "idf.py build" first')
    SERVER.mkdir(exist_ok=True)
    publish_firmware()
    publish_files()
    write_catalog()


if __name__ == "__main__":
    main()
