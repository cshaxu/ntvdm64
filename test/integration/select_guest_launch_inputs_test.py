"""Exercise the real owned-copy selector and generated copy helper, no guest launch."""
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import tempfile

REPO = Path(__file__).resolve().parents[2]
DRIVERS = ("rmmcmp95.386", "compat95.sys", "ioscmp95.386", "pdbcmp95.386", "lfncmp95.386", "LFNCMP95.DLL")

def main():
    helper = REPO / "build/.ninja/build-tools/prepare-test-inputs.cmd"
    if not helper.is_file():
        raise SystemExit("Existing prepare-test-inputs helper is required")
    evidence = Path(tempfile.mkdtemp(prefix="select95-", dir=REPO / "build"))
    tools = evidence / "tools"
    release = evidence / "assets/release"
    (tools / "win95-setup").mkdir(parents=True)
    (tools / "common").mkdir()
    (tools / "test").mkdir()
    release.mkdir(parents=True)
    shutil.copyfile(REPO / "tools/test/select-guest-launch.cmd", tools / "test/select-guest-launch.cmd")
    shutil.copyfile(helper, tools / "test/prepare-test-inputs.cmd")
    (tools / "common/drvcfg.cmd").write_bytes(b"fixture driver config\r\n")
    # Stop at the launcher boundary; this test checks preparation, not Windows.
    (tools / "win95-setup/WIN.CMD").write_bytes(b"@echo off\r\nexit /b 0\r\n")
    for name in (*DRIVERS, "PIF.EXE", "INI.EXE", "KRNLEXEC.SYS"):
        (release / name).write_bytes(("published:" + name).encode("ascii"))
    rows = []
    for missing in (None, *DRIVERS, "wrong-owner"):
        task = evidence / (missing or "success")
        task.mkdir()
        dest = Path(tempfile.mkdtemp(prefix="sel95-", dir="O:/tmp"))
        assert dest.resolve().parent == Path("O:/tmp").resolve()
        try:
            patch = dest / "PATCH"
            patch.mkdir()
            (dest / ".ntvdm64-guest-owner").write_text(str(task if missing != "wrong-owner" else evidence), encoding="ascii")
            for name in (*DRIVERS, "INSIGNIA.386", "NTVDM64.386"):
                (patch / name).write_bytes(("existing:" + name).encode("ascii"))
            if missing in DRIVERS:
                (release / missing).unlink()
            command = f'call "{tools / "test/select-guest-launch.cmd"}" "{dest}" "{task}" 95 0 1 install'
            run = subprocess.run(f'"{os.environ.get("COMSPEC", "cmd.exe")}" /d /c {command}', capture_output=True, timeout=30)
            (task / "output.txt").write_bytes(run.stdout + run.stderr)
            if missing is None:
                assert run.returncode == 0, run.stdout + run.stderr
                for name in DRIVERS:
                    assert (patch / name).read_bytes() == (release / name).read_bytes(), name
            else:
                assert run.returncode != 0, missing
                assert not (task / "selector").exists(), "must fail before launcher selection"
            for name in ("INSIGNIA.386", "NTVDM64.386"):
                assert (patch / name).read_bytes() == ("existing:" + name).encode("ascii")
            if missing == "wrong-owner":
                for name in DRIVERS:
                    assert (patch / name).read_bytes() == ("existing:" + name).encode("ascii")
            rows.append({"case": missing or "success", "exit": run.returncode, "pass": True})
        finally:
            if missing in DRIVERS:
                (release / missing).write_bytes(("published:" + missing).encode("ascii"))
            assert dest.resolve().parent == Path("O:/tmp").resolve()
            shutil.rmtree(dest)
    result = {"cases": rows, "selector_sha256": hashlib.sha256((tools / "test/select-guest-launch.cmd").read_bytes()).hexdigest(), "helper_sha256": hashlib.sha256(helper.read_bytes()).hexdigest(), "scope": "owned-copy preparation with explicit launcher double, no guest launch"}
    (evidence / "result.json").write_text(json.dumps(result, indent=2), encoding="utf-8")
    print(f"PASS {len(rows)} cases: {evidence}")

if __name__ == "__main__":
    main()
