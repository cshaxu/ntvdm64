"""Read-only check of the XP publication and SETVER-configured private copies."""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import zipfile

XP_SHA256 = "3F31A33A1D3C77906E6FC509D7A1152F122892C02BBF060E541F34DD85258EAB"


def table(data):
    assert data[:2] == b"MZ"
    header = struct.unpack_from("<H", data, 8)[0] * 16
    assert data[header + 10:header + 18] == b"SETVERXX"
    start = header + struct.unpack_from("<I", data, header + 20)[0]
    end = start + struct.unpack_from("<H", data, header + 24)[0]
    assert 0 < start < end <= len(data)
    entries = {}
    pos = start
    while data[pos]:
        size = data[pos]
        assert size <= 12 and pos + size + 3 < end
        name = data[pos + 1:pos + size + 1].decode("ascii")
        assert name not in entries
        entries[name] = list(data[pos + size + 1:pos + size + 3])
        pos += size + 3
    return start, end, entries


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--win101", required=True, type=Path)
    parser.add_argument("--win203", required=True, type=Path)
    parser.add_argument("--win95", required=True, type=Path)
    args = parser.parse_args()
    repo = Path(__file__).resolve().parents[2]
    original = (repo / "assets/release/SETVER.EXE").read_bytes()
    assert hashlib.sha256(original).hexdigest().upper() == XP_SHA256
    with zipfile.ZipFile(repo / "assets/winnt.zip") as archive:
        assert original == archive.read("WINNT/SYSTEM32/SETVER.EXE")
    start, end, defaults = table(original)
    results = []
    for path, overrides in (
        (args.win101, {"WIN100.BIN": [3, 30]}),
        (args.win203, {"WIN200.BIN": [3, 20]}),
        (args.win95, {"WIN.COM": [7, 0], "VMM32.VXD": [7, 0]}),
    ):
        configured = path.read_bytes()
        assert len(configured) == len(original)
        assert configured[:start] == original[:start]
        assert configured[end:] == original[end:]
        first, last, entries = table(configured)
        assert (first, last) == (start, end)
        assert entries == defaults | overrides
        results.append({"path": str(path), "sha256": hashlib.sha256(configured).hexdigest().upper(),
                        "overrides": overrides, "only_table_changed": True})
    print(json.dumps({"original_sha256": XP_SHA256, "table_offset": start,
                      "table_size": end - start, "copies": results}, indent=2))


if __name__ == "__main__":
    main()
