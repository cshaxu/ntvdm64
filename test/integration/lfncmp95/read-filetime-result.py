"""Decode the Win16 timestamp diagnostic; no installation-success inference."""
from datetime import datetime, timedelta
import json
from pathlib import Path
import struct
import sys

raw = (Path(sys.argv[1]) / "FTIME16.BIN").read_bytes()
size = {b"FT17":342, b"FT18":362}.get(raw[:4], 0)
if not size or raw[4:8] != b"\x03\0\0\0" or len(raw) != 8+3*size:
    raise SystemExit("Missing or incomplete timestamp report")
rows = []
for i, name in enumerate(("DDEML.DLL", "MCICDA.DRV", "WINASPI.DLL")):
    r = raw[8 + i*size:8 + (i+1)*size]
    handle, converted = struct.unpack_from("<2I", r)
    utc = struct.unpack_from("<Q", r, 28)[0]
    local = struct.unpack_from("<Q", r, 326)[0]
    open_error, time_error, time, date = struct.unpack_from("<4H", r, 334)
    dos = f"{1980+(date>>9):04}-{(date>>5)&15:02}-{date&31:02} {(time>>11):02}:{(time>>5)&63:02}:{(time&31)*2:02}"
    rows.append(dict(name=name, handle=handle, conversionSucceeded=converted,
                     findFileTime=utc, localFileTime=local,
                     findTime=str(datetime(1601,1,1)+timedelta(microseconds=utc//10)),
                     localTime=str(datetime(1601,1,1)+timedelta(microseconds=local//10)),
                     dosOpenError=open_error, dosTimeError=time_error, dosTime=dos,
                     queriesSucceeded=handle!=0xffffffff and converted==1 and not open_error and not time_error))
    if size == 362:
        error = struct.unpack_from("<H", r, 342)[0]
        converted_dos = struct.unpack_from("<Q", r, 344)[0]
        ok = struct.unpack_from("<H", r, 352)[0]
        local_dos = struct.unpack_from("<Q", r, 354)[0]
        rows[-1].update(dosConversionError=error, dosAsFileTime=converted_dos,
                        dosConversionLocalSucceeded=ok, dosConvertedLocal=local_dos,
                        dosConvertedLocalTime=str(datetime(1601,1,1)+timedelta(microseconds=local_dos//10)))
for row in rows:
    row['consistent'] = row.get('dosConversionError') == 0 and row.get('dosConversionLocalSucceeded') == 1 and row.get('dosAsFileTime') == row['findFileTime'] and row.get('dosConvertedLocal') == row['localFileTime']
    row['queriesSucceeded'] = row['queriesSucceeded'] and row['consistent']
print(json.dumps(dict(rows=rows, queriesSucceeded=all(r["queriesSucceeded"] for r in rows)), indent=2))
sys.exit(0 if all(r["queriesSucceeded"] for r in rows) else 1)
