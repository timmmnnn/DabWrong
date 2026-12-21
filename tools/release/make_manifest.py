#!/usr/bin/env python3
"""Write the manifests that the install page and the firmware's update check both read.

Each is an ESP Web Tools manifest (https://esphome.github.io/esp-web-tools/) with one
build per board. ESP Web Tools and the update check both pick a build by chip, so
boards with the same chip need their own manifest:
  manifest.json              Atom Matrix (ESP32) and AtomS3 (ESP32-S3)
  manifest-stickc-plus.json  M5StickC Plus (also ESP32), with its own install button

Each build carries:
  parts  the factory file, which the install page flashes over USB
  ota    the OTA file with its MD5, which ESPHome's http_request update platform
         downloads when you press Install in Home Assistant

Boards whose files aren't in the folder are left out, so an older release with
only the Atom Matrix files still gives a working manifest.json. A manifest with no
board files at all isn't written; the script fails only if none is written.

Usage:
  make_manifest.py --site _site --version 0.3.0 \
      --release-url https://github.com/OWNER/REPO/releases/tag/v0.3.0
"""

import argparse
import hashlib
import json
import sys
from pathlib import Path

# chipFamily must match ESPHome's ESPHOME_VARIANT for the board, or the device
# won't find its build in the manifest. No two boards in one manifest may share a chip.
MANIFESTS = {
    "manifest.json": [
        ("ESP32", "dabwrong", "M5Stack Atom Matrix"),
        ("ESP32-S3", "dabwrong-atoms3", "M5Stack AtomS3"),
    ],
    "manifest-stickc-plus.json": [
        ("ESP32", "dabwrong-stickc-plus", "M5StickC Plus"),
    ],
}


def md5(path: Path) -> str:
    h = hashlib.md5()
    with path.open("rb") as f:
        for chunk in iter(lambda: f.read(65536), b""):
            h.update(chunk)
    return h.hexdigest()


def build_manifest(site: Path, version: str, release_url: str, boards: list) -> dict | None:
    builds = []
    chips = [chip for chip, _, _ in boards]
    assert len(chips) == len(set(chips)), "two boards in one manifest share a chip"
    for chip, prefix, board in boards:
        factory = Path("firmware") / f"{prefix}-{version}.factory.bin"
        ota = Path("firmware") / f"{prefix}-{version}.ota.bin"
        if not (site / factory).is_file():
            print(f"{board}: no {factory}, left out", file=sys.stderr)
            continue
        build = {"chipFamily": chip, "parts": [{"path": factory.as_posix(), "offset": 0}]}
        if (site / ota).is_file():
            build["ota"] = {
                "path": ota.as_posix(),
                "md5": md5(site / ota),
                "summary": f"DabWrong {version} for the {board}",
                "release_url": release_url,
            }
        else:
            print(f"{board}: no {ota}, so this board gets no update offer", file=sys.stderr)
        builds.append(build)
        print(f"{board}: {chip} build added", file=sys.stderr)

    if not builds:
        return None

    return {
        "name": "DabWrong",
        "version": version,
        "home_assistant_domain": "esphome",
        "new_install_prompt_erase": True,
        "builds": builds,
    }


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("--site", type=Path, required=True, help="folder that holds firmware/")
    parser.add_argument("--version", required=True, help="release version without the v, e.g. 0.3.0")
    parser.add_argument("--release-url", required=True, help="the GitHub release page")
    args = parser.parse_args()

    written = 0
    for name, boards in MANIFESTS.items():
        manifest = build_manifest(args.site, args.version, args.release_url, boards)
        out = args.site / name
        if manifest is None:
            print(f"{name}: no board files for it, not written", file=sys.stderr)
            continue
        out.write_text(json.dumps(manifest, indent=2) + "\n")
        print(f"Wrote {out}", file=sys.stderr)
        written += 1

    if not written:
        sys.exit(f"No firmware for version {args.version} in {args.site / 'firmware'}")


if __name__ == "__main__":
    main()
