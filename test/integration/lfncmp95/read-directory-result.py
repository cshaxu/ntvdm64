"""Check original Win95 directory APIs against exact isolated names and bytes."""
import json
from pathlib import Path
import struct
import sys

root = Path(sys.argv[1])
data = (root / "LFNDIR.BIN").read_bytes()
if len(data) != 128:
    raise SystemExit("Incomplete directory witness")
r = struct.unpack("<32I", data)
expected = {0:1, 1:0, 2:1, 3:1, 4:1, 5:0, 6:1, 7:0,
            8:1, 9:1, 10:1, 11:16, 12:1, 13:18, 14:0, 15:145,
            16:1, 17:1, 19:1, 20:1, 21:0, 23:1, 24:1, 25:0,
            26:1, 27:0, 28:0, 30:3, 31:1}
checks = {str(i): r[i] == value for i, value in expected.items()}
checks["shortPathLength"] = 0 < r[18] < 260
checks["currentDirectoryLength"] = 0 < r[22] < 260
checks["enumerationEnd"] = r[29] >> 16 == 18
checks["enumerationCount"] = 2 <= (r[29] & 65535) <= 4
name = "中文 long directory"
longdir = root / name
checks["exactDirectoryName"] = name in {p.name for p in root.iterdir()}
checks["exactChildren"] = longdir.is_dir() and {p.name for p in longdir.iterdir()} == {"data.tmp", "Relative long child"}
checks["payload"] = (longdir / "data.tmp").is_file() and (longdir / "data.tmp").read_bytes() == b"LFN-data"
checks["shortAliasPayload"] = (root / "DIRTST~1" / "data.tmp").is_file() and (root / "DIRTST~1" / "data.tmp").read_bytes() == b"LFN-data"
checks["intermediateAbsent"] = not (root / "Temporary long directory").exists()
result = {"rows": r, "checks": checks, "passed": all(checks.values())}
print(json.dumps(result, indent=2))
sys.exit(0 if result["passed"] else 1)
