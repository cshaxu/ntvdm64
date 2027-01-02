"""Audit the compiled x64 trial, not just the tracked mirror tree."""
from pathlib import Path
from difflib import SequenceMatcher
from subprocess import check_output

graph = Path("build/.ninja/p34")
work = Path("scratch/p124")
stage = Path("scratch/p34")
mirror = Path("src/mvdm-host")
softpc = mirror / "softpc.new"
commands = (stage / "commands.log").read_text().splitlines()
units = [Path(line.split(" -c ")[1]) for line in commands if " -c " in line]


def delta(original, projected):
    a, b = [path.read_bytes().splitlines() for path in (original, projected)]
    ops = SequenceMatcher(None, a, b, autojunk=False).get_opcodes()
    changes = [(j-i, l-k) for tag, i, j, k, l in ops if tag != "equal"]
    return len(changes), sum(n for n, _ in changes), sum(n for _, n in changes)


def report(group, pairs):
    values = [delta(x, y) for x, y in pairs]
    print(group, len(values), "files, hunks/removed/added", tuple(map(sum, zip(*values))))


def compiled(name):
    path, = [p for p in units if p.name.lower() == name]
    return path


for source in (stage / 'dual.txt').read_text().splitlines():
    assert units.count(Path(source).resolve()) == 1, source
machine, = [line for line in commands if ' -c ' in line and Path(line.split(' -c ')[1]).as_posix().endswith('whp/machine.c')]
assert '/FI' not in machine and '/I' not in machine
cpu = (work / 'cpu.c').read_bytes()
assert not any(token in cpu for token in (b'WHv', b'WinHv', b'engine.inc', b'run.inc', b'mm.inc'))
for name in ("dpmiint.c", "nt_timer.c"):
    assert compiled(name).is_relative_to(mirror.resolve())
assert compiled("cpu.c") == work.resolve() / "cpu.c"
assert compiled("demsrch.c") == work.resolve() / "demsrch.c"
assert not any(p.name == "c_main.c" for p in units)
assert (graph / "ntvdm.exe").read_bytes() == (work / "ntvdm.exe").read_bytes()
imports = check_output(["dumpbin", "/imports", work / "ntvdm.exe"]).lower()
normal, delayed = imports.split(b"section contains the following delay load imports")
assert b"winhvplatform.dll" in delayed and b"winhvplatform.dll" not in normal
assert b"winhvemulation.dll" not in imports

host = [(softpc / "host/src" / name, compiled(name))
        for name in ("copy_fnc.c", "nt_error.c", "nt_cpu.c", "nt_timer.c")]
host += [(mirror / "dos/command/cmdexec.c", compiled("cmdexec.c")),
         (mirror / "dpmi32/dpmiint.c", compiled("dpmiint.c")),
         (softpc / "host/inc/insignia.h", stage / "insignia.h"),
         (softpc / "base/inc/sas.h", stage / "sas.h"),
         (softpc / "base/ccpu386/c_main.c", compiled("cpu.c")),
         (mirror / "dos/dem/demsrch.c", compiled("demsrch.c"))]
for x, y in host:
    print(x.name, *delta(x, y))
report("P143 mirror sample", host)
report("Other projected ABI files", [
    (mirror / "dos/dem/dosdef.h", work / "dosdef.h"),
    (softpc / "base/cvidc/evid_c.h", stage / "evid_c.h"),
    (softpc / "base/cvidc/ev_glue.c", compiled("ev_glue.c")),
    (softpc / "base/cpu/src/evid/vglob.c", compiled("vglob.c"))])
video = [(p, compiled(p.name.lower())) for p in (graph / "generated/cvidc").glob("S*.c")]
assert len(video) == 34
report("Generated VGA", video)
