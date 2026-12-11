from pathlib import Path
import argparse
import struct
import zlib
import zipfile

ROOT = Path(__file__).resolve().parent
VERSION = "0.3.0"


def png_chunk(name, value):
    return struct.pack(">I", len(value)) + name + value + struct.pack(">I", zlib.crc32(name + value))


def icon():
    # A simple slider glyph on a charcoal background.
    rows = bytearray()
    for y in range(256):
        rows.append(0)
        for x in range(256):
            panel = 24 <= x < 232 and 24 <= y < 232
            knob = (x - 128)**2 + (y - 128)**2 <= 18**2
            track = 52 <= x <= 203 and 123 <= y <= 132
            if knob:
                rgb = (220, 244, 250)
            elif track:
                rgb = (60, 212, 223) if x < 128 else (71, 85, 99)
            else:
                rgb = (24, 36, 46) if panel else (15, 24, 32)
            rows.extend(rgb)
    return (b"\x89PNG\r\n\x1a\n" + png_chunk(b"IHDR", struct.pack(">IIBBBBB", 256, 256, 8, 2, 0, 0, 0))
            + png_chunk(b"IDAT", zlib.compress(rows, 9)) + png_chunk(b"IEND", b""))


def main():
    parser = argparse.ArgumentParser(description="Package a local candidate without installing or publishing it.")
    parser.add_argument("destination", type=Path, help="Directory for the output ZIP")
    args = parser.parse_args()
    out = args.destination / f"AimAssistScale-{VERSION}.zip"
    entries = {name: (ROOT / name).read_bytes() for name in ("README.md", "manifest.json", "CHANGELOG.md")}
    entries["plugins/AimAssistScale.dll"] = (ROOT / "build/AimAssistScale.dll").read_bytes()
    entries["icon.png"] = icon()
    for doc in sorted((ROOT / "docs").rglob("*.md")):
        entries[doc.relative_to(ROOT).as_posix()] = doc.read_bytes()
    for file in sorted((ROOT / "mod").rglob("*")):
        if file.is_file():
            entries["mods/AimAssistScale/" + file.relative_to(ROOT / "mod").as_posix()] = file.read_bytes()
    with zipfile.ZipFile(out, "x", zipfile.ZIP_DEFLATED) as archive:
        for name, data in entries.items():
            archive.writestr(name, data)
    print(out)


if __name__ == "__main__":
    main()
