"""Corrupted SHCC/CREG inputs must fail normally or remain parseable."""
import argparse
import pathlib
import random
import subprocess
import ctypes
from ctypes import wintypes
import msvcrt
from contextlib import contextmanager

parser = argparse.ArgumentParser()
parser.add_argument('--reg', required=True)
parser.add_argument('--win31', required=True)
parser.add_argument('--system', required=True)
parser.add_argument('--out', required=True)
parser.add_argument('--winpath', help='Default: WINPATH.EXE beside REG.EXE')
args = parser.parse_args()
repo = pathlib.Path(__file__).resolve().parents[3]
out = pathlib.Path(args.out).resolve()
assert out.is_relative_to(repo / 'build') and not out.exists()
out.mkdir(parents=True)
exe = str(pathlib.Path(args.reg).resolve())
rng = random.Random(20261203)


@contextmanager
def oversized_prefix(path, prefix):
    """Preserve a valid low-DWORD prefix without allocating a 4 GiB file."""
    kernel = ctypes.WinDLL('kernel32', use_last_error=True)
    ioctl = kernel.DeviceIoControl
    ioctl.argtypes = [wintypes.HANDLE, wintypes.DWORD, wintypes.LPVOID,
                     wintypes.DWORD, wintypes.LPVOID, wintypes.DWORD,
                     ctypes.POINTER(wintypes.DWORD), wintypes.LPVOID]
    ioctl.restype = wintypes.BOOL
    allocated = kernel.GetCompressedFileSizeW
    allocated.argtypes = [wintypes.LPCWSTR, ctypes.POINTER(wintypes.DWORD)]
    allocated.restype = wintypes.DWORD
    try:
        with path.open('wb') as stream:
            returned = wintypes.DWORD()
            sparse = ioctl(msvcrt.get_osfhandle(stream.fileno()), 0x900C4,
                           None, 0, None, 0, ctypes.byref(returned), None)
            if not sparse:
                raise OSError(ctypes.get_last_error(), 'FSCTL_SET_SPARSE failed')
            stream.write(prefix)
            stream.seek((1 << 32) + len(prefix) - 1)
            stream.write(b'\0')
        assert path.stat().st_size == (1 << 32) + len(prefix)
        high = wintypes.DWORD()
        low = allocated(str(path), ctypes.byref(high))
        assert low != 0xFFFFFFFF or not ctypes.get_last_error()
        assert (high.value << 32) + low < len(prefix) + 2 * 1024 * 1024
        yield
    finally:
        path.unlink(missing_ok=True)


for name, source in [('shcc', args.win31), ('creg', args.system)]:
    original = pathlib.Path(source).read_bytes()
    case = out / (name + '.dat')
    case.write_bytes(original)
    normal = subprocess.run([exe, 'list', str(case), '0', '1'],
                            capture_output=True, timeout=10)
    assert normal.returncode == 0, (name, normal.stderr)
    with oversized_prefix(case, original):
        result = subprocess.run([exe, 'list', str(case), '0', '1'],
                                capture_output=True, timeout=10)
        assert result.returncode == 1 and not result.stdout, (name, result.returncode, result.stdout)
    print('PASS', name, 'valid small input and sparse oversized-prefix rejection')
    for index in range(80):
        data = bytearray(original)
        if index < 20:
            del data[rng.randrange(len(data)):]
        else:
            for _ in range(1 + index % 4):
                pos = rng.randrange(len(data))
                data[pos] ^= 1 << rng.randrange(8)
        case.write_bytes(data)
        result = subprocess.run([exe, 'list', str(case), '0', '1'],
                                capture_output=True, timeout=10)
        assert result.returncode in (0, 1), (name, index, result.returncode, result.stderr)
    print('PASS', name, '80 truncated or mutated inputs without abnormal termination')

winpath = str(pathlib.Path(args.winpath).resolve() if args.winpath
              else pathlib.Path(exe).with_name('WINPATH.EXE'))
discovery = out / 'discovery'
discovery.mkdir()
(discovery / 'MAIN.GRP').write_bytes(b'')
ini = discovery / 'PROGMAN.INI'
prefix = b'[Groups]\r\nGroup1=O:\\OLD\\MAIN.GRP\r\n'
ini.write_bytes(prefix)
normal = subprocess.run([winpath, 'discover', '31', str(discovery)],
                        capture_output=True, timeout=10)
assert normal.returncode == 0 and b'OLD_ROOT=O:\\OLD' in normal.stdout, (normal.stdout, normal.stderr)
with oversized_prefix(ini, prefix):
    result = subprocess.run([winpath, 'discover', '31', str(discovery)],
                            capture_output=True, timeout=10)
    assert result.returncode == 2 and not result.stdout, (result.returncode, result.stdout)
print('PASS WINPATH discovery small input and sparse oversized-prefix rejection')
