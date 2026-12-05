"""Check original guest task-exit cleanup without explicit child file close."""
import json
from pathlib import Path
import struct
import sys
root = Path(sys.argv[1])
data = (root / "LFNEXIT.BIN").read_bytes()
if len(data) != 80:
    raise SystemExit("Incomplete lifetime witness")
values = struct.unpack("<20I", data)
rows = []
for i, code in enumerate((36, 99)):
    fields = values[i*10:(i+1)*10]
    rows.append({"mode": "normal exit" if i == 0 else "terminated",
                 "fields": fields,
                 "passed": fields == (1, 0, 32, 1, 0, code, 1, 1, 1, 1)})
p = root / "WINDOWS" / "Exit cleanup long.tmp"
exact = p.name in {f.name for f in p.parent.iterdir()}
bytes_match = exact and p.read_bytes() == b"LFN-data"
result = {"cases": rows, "exactName": exact, "bytesMatch": bytes_match,
          "passed": bytes_match and all(r["passed"] for r in rows)}
print(json.dumps(result, indent=2))
sys.exit(0 if result["passed"] else 1)
