"""Verify immutable guest inputs in an isolated product test package."""
import csv
import hashlib
import json
from pathlib import Path, PurePosixPath
import sys
import zipfile


def main():
    if len(sys.argv) < 3:
        raise SystemExit("usage: verify-guest-media.py PACKAGE_ROOT MANIFEST [PACKAGE_RECEIPT ...]")
    root = Path(sys.argv[1]).resolve(strict=True)
    manifest = json.loads(Path(sys.argv[2]).read_text(encoding="utf-8"))
    if manifest.get("schema") != "ntvdm64.guest-archive.v1" or not manifest.get("files"):
        raise ValueError("invalid or empty guest manifest")
    archive = Path(__file__).resolve().parents[2] / "assets/winnt.zip"
    if hashlib.sha256(archive.read_bytes()).hexdigest().casefold() != manifest["archive_sha256"].casefold():
        raise ValueError("guest archive hash mismatch")
    archive_rows = manifest["files"] + manifest.get("archive_only", [])
    archive_paths = {row["path"].casefold(): row for row in archive_rows}
    if len(archive_paths) != len(archive_rows):
        raise ValueError("duplicate archive manifest path")
    with zipfile.ZipFile(archive) as zipped:
        members = [item for item in zipped.infolist() if not item.is_dir()]
        if len(members) != len(archive_paths) or {item.filename.casefold() for item in members} != set(archive_paths):
            raise ValueError("guest archive membership mismatch")
        for item in members:
            row = archive_paths[item.filename.casefold()]
            data = zipped.read(item)
            if len(data) != row["bytes"] or hashlib.sha256(data).hexdigest().casefold() != row["sha256"].casefold():
                raise ValueError(f"guest archive identity mismatch: {item.filename}")
    configurable = {"system.ini", "system32/autoexec.nt", "system32/config.nt"}
    # The archive also contains a historical native VCDEX sample. S41 replaces
    # only this host DLL with the coherently built product provider; guest
    # identities remain bound to the immutable archive manifest.
    product_file = root / "product-system32-manifest.json"
    product = json.loads(product_file.read_text(encoding="utf-8-sig")) if product_file.is_file() else []
    optical = [row for row in product if row.get("Name", "").casefold() == "vcdex.dll"]
    if len(optical) > 1:
        raise ValueError("duplicate VCDEX host records")
    host_hash = None
    if optical:
        row = optical[0]
        if row.get("RelativePath", "").replace("\\", "/").casefold() != "system32/vcdex.dll":
            raise ValueError("invalid VCDEX host path")
        host_hash = row["Sha256"]
    failures = []
    guest_hashes = {}
    for receipt_path in sys.argv[3:]:
        with Path(receipt_path).open(encoding="utf-8-sig", newline="") as receipt:
            for row in csv.DictReader(receipt):
                if row["role"] == "guest":
                    key = row["path"].replace("\\", "/").casefold()
                    if PurePosixPath(key).parts != ("system32", PurePosixPath(key).name) or key in guest_hashes:
                        raise ValueError(f"invalid guest receipt path: {key}")
                    guest_hashes[key] = row["sha256"]
        if not guest_hashes:
            raise ValueError("empty guest receipt")
    checked = 0
    seen = set()
    for entry in manifest["files"]:
        path = PurePosixPath(entry["path"])
        if len(path.parts) < 2 or path.parts[0].casefold() != "winnt" or any(
            part in (".", "..") or "\\" in part or ":" in part for part in path.parts
        ):
            raise ValueError(f"invalid guest manifest path: {path}")
        relative = PurePosixPath(*path.parts[1:])
        key = str(relative).casefold()
        if key in seen:
            raise ValueError(f"duplicate guest manifest path: {path}")
        seen.add(key)
        target = root.joinpath(*relative.parts)
        if not target.is_file():
            failures.append(f"missing: {relative}")
            continue
        if key in configurable:
            continue
        digest = hashlib.sha256(target.read_bytes()).hexdigest()
        # The current archive is authoritative. Historical migration receipts
        # must not silently override a member now delivered by winnt.zip.
        expected = host_hash if key == "system32/vcdex.dll" and host_hash else entry["sha256"]
        if digest.casefold() != expected.casefold():
            failures.append(f"hash mismatch: {relative}")
            continue
        checked += 1
    for key in guest_hashes.keys() - seen:
        target = root / key
        if not target.is_file() or hashlib.sha256(target.read_bytes()).hexdigest() != guest_hashes[key].casefold():
            failures.append(f"missing or mismatched receipt file: {key}")
        else:
            checked += 1
    if failures:
        print("\n".join(failures), file=sys.stderr)
        raise SystemExit(1)
    print(f"PASS guest media: {checked} archive/declared host identities; configuration excluded")


if __name__ == "__main__":
    main()
