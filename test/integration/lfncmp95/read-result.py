"""Read the authored seven-case LFNCMP95 witness and verify actual file names.
Usage: python read-result.py DRIVE_ROOT
A Win32 success with a differently spelled host filename is a failure.
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import sys

parser = argparse.ArgumentParser()
parser.add_argument('root', type=Path)
parser.add_argument('--ordinary', action='store_true', help='Require ordinary build: diagnostic fields must be absent')
args = parser.parse_args()
root = args.root
raw = (root / 'LFNTEST.BIN').read_bytes()
if len(raw) != 7204 or struct.unpack_from('<2I', raw) != (0x314e464c, 7):
    raise SystemExit('Incomplete or unsupported witness report')
fields = ('opened error wrote writeCount seek read readCount matched closed '
          'duplicateClose duplicateError reopened').split()
cases = [dict(zip(fields, struct.unpack_from('<12I', raw, 48 + i * 48)))
         for i in range(7)]
acp, oem = struct.unpack_from('<2I', raw, 7196)
# The Chinese case is encoded for the admitted CP936 guest. Do not reinterpret
# it as CP1252 merely because the host uses that ACP.
# Independent original guest NLS calls establish this 1995 CP936 table's
# mapping. Byte80 is U+0080 here; assuming a modern Euro mapping was wrong.
nls_path = root / 'LFNCP.BIN'
nls = struct.unpack('<8I', nls_path.read_bytes()) if nls_path.exists() else None
nls_confirmed = nls == (2, 0x4e2d, 0x6587, 1, 0x80, 0, 1, 0x80)
names = ['LFNSHORT.TMP', 'Long file name.tmp', ' LEAD.TMP',
         '\u4e2d\u6587 long.tmp', None, None, 'Euro \u0080.tmp' if nls_confirmed else 'Euro \u20ac.tmp']
for i, (case, name) in enumerate(zip(cases, names)):
    if name is None:
        case['passed'] = not case['opened'] and case['error'] == (3 if i == 4 else 2)
        continue
    file = root / 'WINDOWS' / name
    case['expectedName'] = name
    case['exactNameExists'] = file.exists()
    case['actualBytesMatch'] = file.exists() and file.read_bytes() == b'LFN-data'
    case['apiPassed'] = tuple(case[k] for k in fields) == (1,0,1,8,0,1,8,1,1,0,6,1)
    case['passed'] = case['apiPassed'] and case['actualBytesMatch']
bounds = struct.unpack_from('<4I', raw, 7124)
protections = struct.unpack_from('<14I', raw, 7140)
protection_unchanged = protections[:7] == protections[7:] and protections[5] == 1
file_cases_passed = acp == 936 and all(c['passed'] for c in cases)
result = dict(reportBytes=len(raw), reportSha256=hashlib.sha256(raw).hexdigest(),
              guestACP=acp, guestOEM=oem, charsetFixtureApplicable=acp == 936,
              cases=cases, bounds=bounds, boundsPassed=bounds == (0,87,87,206),
              originalGuestNls=nls, originalGuestNlsConfirmed=nls_confirmed,
              protectionUnchanged=protection_unchanged, ordinaryBuild=args.ordinary,
              fileCasesPassed=file_cases_passed,
              allPassed=file_cases_passed and nls_confirmed and
              ((bounds == (0xffffffff,)*4) if args.ordinary else
               (bounds == (0,87,87,206) and protection_unchanged)))
print(json.dumps(result, ensure_ascii=True, indent=2))
sys.exit(0 if result['allPassed'] else 1)