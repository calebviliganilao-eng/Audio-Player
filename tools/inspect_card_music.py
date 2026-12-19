"""Read MP3 metadata without modifying the card; print a JSON inventory.

Usage: python inspect_card_music.py E:/
Requires mutagen==1.47.0. Filesystem enumeration is not assumed to be the
MP3-TF playback order; confirm that mapping before generating firmware metadata.
"""

import argparse
import hashlib
import json
import math
from pathlib import Path

from mutagen.mp3 import MP3


def inspect(root):
    root = root.resolve(strict=True)
    if not root.is_dir():
        raise ValueError("The card path must be a directory.")
    tracks = []
    for path in root.rglob("*"):
        if path.is_symlink() or not path.is_file() or path.suffix.lower() != ".mp3":
            continue
        audio = MP3(path)
        if not math.isfinite(audio.info.length) or audio.info.length <= 0:
            raise ValueError(f"Invalid duration: {path}")
        title_tag = audio.tags.get("TIT2") if audio.tags else None
        title = str(title_tag).strip() if title_tag else ""
        with path.open("rb") as stream:
            digest = hashlib.file_digest(stream, "sha256").hexdigest()
        tracks.append({
            "path": str(path.relative_to(root)),
            "title": title or path.stem,
            "title_source": "ID3 TIT2" if title else "filename",
            "duration_ms": round(audio.info.length * 1000),
            "size_bytes": path.stat().st_size,
            "sha256": digest,
            "playback_index": None,
        })
    if not tracks:
        raise ValueError("No MP3 files found on the supplied card path.")
    return {"card_path": str(root), "tracks": tracks}


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("card", type=Path)
    args = parser.parse_args()
    try:
        inventory = inspect(args.card)
    except Exception as error:
        parser.exit(1, f"Could not read card metadata: {error}\n")
    print(json.dumps(inventory, ensure_ascii=False, indent=2))
