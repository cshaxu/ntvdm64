"""Preserve NTFS alternate names and timestamps across isolated test-tree copies."""
import argparse
import ctypes as c
from ctypes import wintypes as w
import json
import os
from pathlib import Path

class FindData(c.Structure):
    _fields_ = [("attrs", w.DWORD), ("created", w.FILETIME),
                ("accessed", w.FILETIME), ("written", w.FILETIME),
                ("high", w.DWORD), ("low", w.DWORD), ("r0", w.DWORD),
                ("r1", w.DWORD), ("name", w.WCHAR * 260),
                ("alias", w.WCHAR * 14)]

api = c.WinDLL("kernel32", use_last_error=True)
api.FindFirstFileW.argtypes = [w.LPCWSTR, c.POINTER(FindData)]
api.FindFirstFileW.restype = w.HANDLE
api.FindClose.argtypes = [w.HANDLE]
api.CreateFileW.argtypes = [w.LPCWSTR, w.DWORD, w.DWORD, c.c_void_p,
                          w.DWORD, w.DWORD, w.HANDLE]
api.CreateFileW.restype = w.HANDLE
api.SetFileShortNameW.argtypes = [w.HANDLE, w.LPCWSTR]
api.CloseHandle.argtypes = [w.HANDLE]
api.SetFileTime.argtypes = [w.HANDLE, c.POINTER(w.FILETIME), c.POINTER(w.FILETIME), c.POINTER(w.FILETIME)]
INVALID = c.c_void_p(-1).value

def metadata(path):
    data = FindData()
    handle = api.FindFirstFileW(str(path), c.byref(data))
    if handle == INVALID:
        raise c.WinError(c.get_last_error())
    api.FindClose(handle)
    return data

def capture(root):
    rows = []
    for parent, dirs, files in os.walk(root):
        for name in dirs + files:
            path = Path(parent) / name
            data = metadata(path)
            if data.attrs & 0x400:
                raise ValueError("Reparse links are outside this test-copy contract")
            times = [[t.dwLowDateTime, t.dwHighDateTime]
                     for t in (data.created, data.accessed, data.written)]
            rows.append({"path": path.relative_to(root).as_posix(),
                         "short": data.alias, "times": times})
    return rows

def restore(root, rows):
    for row in sorted(rows, key=lambda r: len(Path(r['path']).parts), reverse=True):
        relative = Path(row["path"])
        if relative.is_absolute() or ".." in relative.parts:
            raise ValueError("Manifest path escapes the copied tree")
        path = (root / relative).resolve(strict=True)
        if not path.is_relative_to(root) or path == root:
            raise ValueError("Manifest path escapes the copied tree")
        alias = row["short"]
        if any(ch in alias for ch in "/\\\\:"):
            raise ValueError("Invalid alternate name")
        data = metadata(path)
        if data.attrs & 0x400:
            raise ValueError("Reparse links are outside this test-copy contract")
        rename = bool(alias) and data.alias != alias
        handle = api.CreateFileW(str(path), 0x100 | (0x10000 if rename else 0),
                                 7, None, 3, 0x02000000, None)
        if handle == INVALID:
            raise c.WinError(c.get_last_error())
        try:
            if rename and not api.SetFileShortNameW(handle, alias):
                raise c.WinError(c.get_last_error())
            times = [w.FILETIME(*v) for v in row["times"]]
            if not api.SetFileTime(handle, *(c.byref(t) for t in times)):
                raise c.WinError(c.get_last_error())
        finally:
            api.CloseHandle(handle)
        restored = metadata(path)
        actual = [[t.dwLowDateTime, t.dwHighDateTime]
                  for t in (restored.created, restored.accessed, restored.written)]
        if (alias and restored.alias != alias) or actual != row["times"]:
            raise RuntimeError("Copied metadata mismatch: " + str(path))

if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("mode", choices=("capture", "restore"))
    parser.add_argument("root", type=Path)
    parser.add_argument("manifest", type=Path)
    args = parser.parse_args()
    root = args.root.resolve(strict=True)
    if args.mode == "capture":
        rows = capture(root)
        args.manifest.write_text(json.dumps(rows, ensure_ascii=False, indent=2) + "\n",
                                 encoding="utf-8")
    else:
        rows = json.loads(args.manifest.read_text(encoding="utf-8-sig"))
        restore(root, rows)
    print(f"{args.mode}: {len(rows)} file metadata records")
