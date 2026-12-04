"""Exercise the real native INI editor and its Windows driver-policy caller."""
import argparse
import pathlib
import subprocess

p = argparse.ArgumentParser()
p.add_argument('--tool', required=True)
p.add_argument('--out', required=True)
a = p.parse_args()
repo = pathlib.Path(__file__).resolve().parents[3]
out = pathlib.Path(a.out).resolve()
assert out.is_relative_to(repo / 'build') and not out.exists(), 'Fresh build-owned output required'
out.mkdir(parents=True)
tool = str(pathlib.Path(a.tool).resolve())
cases = 0

def invoke(*args, status=0):
    global cases
    r = subprocess.run([tool, *map(str, args)], capture_output=True)
    assert r.returncode == status, (args, r.returncode, r.stdout, r.stderr)
    cases += 1
    return r.stdout

def fixture(name, content):
    file = out / name
    file.write_bytes(content)
    return file

for ending in [b'\r\n', b'\n', b'\r']:
    original = ending.join([b'; untouched \xe9 !%&<>', b'[boot]', b'  network.drv \t= old.drv  ; keep', b'other=unchanged', b'[386Enh]', b'device=one.386', b'; device=two.386', b'[tail]', b'z=last'])
    f = fixture(f'newline-{len(ending)}-{ending.hex()}.ini', original)
    for value in ['', 'wfwnet.drv']:
        target = out / (f.name + ('-empty' if not value else '-network'))
        invoke(f, target, 'set', 'BOOT', 'network.drv', value, '--codepage', 1252)
        assert target.read_bytes() == original.replace(b'old.drv', value.encode())
        assert invoke('get', target, 'boot', 'network.drv', '--codepage', 1252) == value.encode()
    listing = invoke('list', f, '--codepage', 1252).decode()
    assert '1\tactive\t386Enh\tdevice\tone.386\n' in listing
    assert '2\tcommented\t386Enh\tdevice\ttwo.386\n' in listing
    dest = out / (f.name + '-second')
    invoke(f, dest, 'set', '386Enh', 'device', 'new.386', '--occurrence', 2)
    assert dest.read_bytes() == original.replace(b'two.386', b'new.386')
    target = out / (f.name + '-uncomment')
    invoke(dest, target, 'uncomment', '386Enh', 'device', '--occurrence', 2)
    assert target.read_bytes() == original.replace(b'; device=two.386', b' device=new.386')
    target = out / (f.name + '-delete')
    invoke(f, target, 'delete', '386Enh', 'device', '--occurrence', 1)
    assert target.read_bytes() == original.replace(b'device=one.386'+ending, b'')
    target = out / (f.name + '-append')
    invoke(f, target, 'append', '386Enh', 'device', '*vmd')
    assert target.read_bytes() == original.replace(b'[386Enh]'+ending, b'[386Enh]'+ending+b'device=*vmd'+ending)
    assert f.read_bytes() == original
    invoke(f, target, 'set', 'boot', 'network.drv', 'new', status=1)
    assert target.read_bytes() == original.replace(b'[386Enh]'+ending, b'[386Enh]'+ending+b'device=*vmd'+ending)

# Ordinary configuration operations ignore commented keys. Explicit occurrence
# access remains available to the driver-policy editor, without activating them.
for marker in (b';', b'#'):
    original = b'[boot]\r\n' + marker + b'mouse.drv=backup.drv\r\nmouse.drv=live.drv\r\n'
    f = fixture('active-'+marker.hex()+'.ini', original)
    assert invoke('get', f, 'boot', 'mouse.drv') == b'live.drv'
    assert invoke('get', f, 'boot', 'mouse.drv', '--occurrence', 1) == b'backup.drv'
    dest = out / (f.name+'-set')
    invoke(f, dest, 'set', 'boot', 'mouse.drv', 'new.drv')
    assert dest.read_bytes() == original.replace(b'live.drv', b'new.drv')
    dest = out / (f.name+'-delete')
    invoke(f, dest, 'delete', 'boot', 'mouse.drv')
    assert dest.read_bytes() == original.replace(b'mouse.drv=live.drv\r\n', b'')
    only = fixture('comment-only-'+marker.hex()+'.ini', b'[boot]\r\n'+marker+b'mouse.drv=backup.drv\r\n')
    invoke('get', only, 'boot', 'mouse.drv', status=2)
    for operation in ('set', 'delete'):
        dest = out / (only.name+'-'+operation)
        args = [only, dest, operation, 'boot', 'mouse.drv']
        if operation == 'set':
            args.append('new.drv')
        invoke(*args, status=2)
        assert not dest.exists()
    assert f.read_bytes() == original

for name, data, section, key in [
    ('nul', b'[s]\nx=\0', 's', 'x'),
    ('duplicate', b'[s]\nx=a\n[S]\nx=b', 's', 'x'),
    ('repeated-key', b'[s]\nx=a\nx=b', 's', 'x'),
    ('missing-key', b'[s]\ny=1', 's', 'x'),
    ('missing-section', b'[t]\nx=1', 's', 'x'),
    ('utf16', '[s]\nx=1'.encode('utf-16'), 's', 'x'),
]:
    f = fixture(name+'.ini', data)
    target = out / (name+'.candidate')
    invoke(f, target, 'set', section, key, 'new', status=2)
    assert not target.exists() and f.read_bytes() == data

f = fixture('flags.ini', b'[s]\nx=old\n')
invoke(f, out/'flags-result.ini', 'set', 's', 'x', '--codepage')
assert invoke('get', out/'flags-result.ini', 's', 'x') == b'--codepage'
# Unicode filesystem names are independent of the file's selected code page.
f = fixture('中文.ini', '[窗口]\r\n名称=原值\r\n路径=C:\\旧目录\\文件.exe ; 注释\r\n'.encode('gbk'))
new = out / '中文-output.ini'
invoke(f, new, 'set', '窗口', '名称', '新值', '--codepage', 936)
assert new.read_bytes() == f.read_bytes().replace('原值'.encode('gbk'), '新值'.encode('gbk'))
assert invoke('get', new, '窗口', '路径', '--codepage', 936).decode() == 'C:\\旧目录\\文件.exe'
invoke(f, out/'unrepresentable.ini', 'set', '窗口', '名称', '🙂', '--codepage', 936, status=2)
utf8 = fixture('utf8.ini', b'\xef\xbb\xbf'+ '[s]\nx=原值\n'.encode())
invoke(utf8, out/'utf8-result.ini', 'set', 's', 'x', '新值')
assert (out/'utf8-result.ini').read_bytes() == b'\xef\xbb\xbf'+'[s]\nx=新值\n'.encode()
preamble = fixture('preamble.ini', b'\xef\xbb\xbfx=one\n[s]\ny=2')
invoke(preamble, out/'preamble-result.ini', 'append', '', 'z', 'two')
assert (out/'preamble-result.ini').read_bytes() == b'\xef\xbb\xbfz=two\r\nx=one\n[s]\ny=2'
# DBCS trail bytes that resemble ASCII case pairs are distinct characters.
left, right = bytes([0x81, 0x41]), bytes([0x81, 0x61])
f932 = fixture('cp932.ini', b'['+left+b']\nx=one\n['+right+b']\nx=two\n[s]\n'+left+b'=first\n'+right+b'=second\n')
assert invoke('get', f932, left.decode('cp932'), 'x', '--codepage', 932) == b'one'
assert invoke('get', f932, right.decode('cp932'), 'x', '--codepage', 932) == b'two'
listing = invoke('list', f932, '--codepage', 932).decode()
assert '1\tactive\ts\t'+left.decode('cp932')+'\tfirst\n' in listing
assert '1\tactive\ts\t'+right.decode('cp932')+'\tsecond\n' in listing
# Reject retired business commands without touching source or an existing output.
for operation in ['replace-root','replace-text','drop-file','install-files','select-files','remove-files']:
    invoke(f, new, operation, 's', 'x', 'v', status=2)
assert new.read_bytes() == f.read_bytes().replace('原值'.encode('gbk'), '新值'.encode('gbk'))

policy = repo/'tools/common/drvcfg.cmd'
original = b'; unrelated !%&\xe9\r\n[386Enh]\r\ndevice=other.386\r\n[tail]\nx=y'
f = fixture('drivers.ini', original)
def drivers(source, target, action, settings, status=0):
    command = 'cmd.exe /d /s /c "' + ' '.join('"'+str(x)+'"' for x in [policy,source,target,tool,action,r'O:\fixture',settings]) + '"'
    r = subprocess.run(command,capture_output=True)
    assert (r.returncode == 0) == (status == 0), (r.stdout,r.stderr)
    return target
installed = drivers(f,out/'drivers-installed.ini','install','off=A.386;on=B.386')
expected = original.replace(b'[386Enh]\r\n', b'[386Enh]\r\n;device=O:\\fixture\\PATCH\\A.386\r\ndevice=O:\\fixture\\PATCH\\B.386\r\n')
assert installed.read_bytes() == expected
selected = drivers(installed,out/'drivers-selected.ini','select','on=A.386;off=B.386')
assert selected.read_bytes() == expected.replace(b';device=O:\\fixture\\PATCH\\A.386', b'device=O:\\fixture\\PATCH\\A.386').replace(b'device=O:\\fixture\\PATCH\\B.386', b';device=O:\\fixture\\PATCH\\B.386')
removed = drivers(selected,out/'drivers-removed.ini','remove','on=A.386;on=B.386')
assert removed.read_bytes() == original
drivers(f,out/'drivers-missing.ini','select','on=A.386',1)
assert not (out/'drivers-missing.ini').exists() and not list(out.glob('*.work'))
print(f'PASS {cases} native INI checks; driver install/select/remove, missing-entry rejection and candidate cleanup')

invalid = fixture('invalid-utf8.ini', b'[s]\nx=\xff\n')
invoke('get', invalid, 's', 'x', '--codepage', 65001, status=2)
invoke('list', invalid, '--codepage', 65001, status=2)
duplicate = fixture('duplicate-drivers.ini', b'[386Enh]\r\ndevice=C:\\one\\A.386\r\ndevice=keep.386\r\n;device=C:\\two\\A.386\r\n')
deduped = drivers(duplicate,out/'deduped.ini','install','on=A.386')
assert deduped.read_bytes() == b'[386Enh]\r\ndevice=O:\\fixture\\PATCH\\A.386\r\ndevice=keep.386\r\n'
drivers(duplicate,out/'duplicate-rejected.ini','select','on=A.386',1)
assert not (out/'duplicate-rejected.ini').exists() and not list(out.glob('*.work'))
print(f'PASS final {cases} INI checks plus duplicate-driver deduplication/rejection and .work cleanup')
