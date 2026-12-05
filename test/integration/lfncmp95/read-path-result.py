"""Verify original Win32 relative-path results and exact isolated files."""
import json
from pathlib import Path
import struct
import sys

root = Path(sys.argv[1])
data = (root / "LFNPATH.BIN").read_bytes()
if len(data) != 104:
    raise SystemExit("Incomplete path witness")
values = struct.unpack("<26I", data)
rows = []
for i, name in enumerate(("Relative long.tmp", "Drive relative.tmp", "Root relative.tmp")):
    fields = values[2 + 8*i:10 + 8*i]
    path = root / "WINDOWS" / name
    exact = name in {p.name for p in path.parent.iterdir()}
    content = exact and path.read_bytes() == b"LFN-data"
    rows.append({"name": name, "fields": fields, "exactName": exact,
                 "bytesMatch": content,
                 "passed": fields == (1, 0, 1, 1, 1, 1, 1, 1) and content})
result = {"previousDirectoryLength": values[0], "setDirectory": values[1],
          "cases": rows,
          "passed": 0 < values[0] < 260 and values[1] == 1
                    and all(row["passed"] for row in rows)}
print(json.dumps(result, indent=2))
sys.exit(0 if result["passed"] else 1)
