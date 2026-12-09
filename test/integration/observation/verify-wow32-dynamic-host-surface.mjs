import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions } from '../../support/fixture-process.mjs';

const { RepositoryRoot, Dumpbin } = fixtureOptions(['RepositoryRoot'], ['Dumpbin']);
const root = path.resolve(RepositoryRoot);
const wow = path.join(root, 'src/mvdm-host/wow32');
const read = file => fs.readFileSync(path.join(wow, file), 'utf8');
const system = process.env.SystemRoot;
assert(system, 'Missing SystemRoot');
const systemX86 = path.join(system, process.env.ProgramFiles?.endsWith('(x86)') || process.env['ProgramFiles(x86)']
    ? 'SysWOW64' : 'System32');
const exports = file => execFileSync(Dumpbin ?? 'dumpbin.exe', ['/exports', path.join(systemX86, file)],
    { encoding: 'utf8', windowsHide: true, timeout: 30000 });
function checkNames(file, names) {
    const observed = new Set(Array.from(exports(file).matchAll(/^\s*\d+\s+\S+\s+\S+\s+(\S+)/gm), match => match[1].toLowerCase()));
    assert.deepEqual(names.filter(name => !observed.has(name.toLowerCase())), [], file + ' missing named exports');
    console.log(file + ' named exports: ' + names.length);
}
const ordinals = Array.from(read('wsext.c').matchAll(/\(char \*\)\s*([0-9]+)/g), match => Number(match[1]));
assert.equal(ordinals.length, 49);
const found = new Set(Array.from(exports('WSOCK32.DLL').matchAll(/^\s*(\d+)\s+/gm), match => Number(match[1])));
assert.deepEqual(ordinals.filter(ordinal => !found.has(ordinal)), [], 'Missing WSOCK32 ordinal exports');
console.log('WSOCK32 ordinal exports: ' + ordinals.length);
checkNames('WINSPOOL.DRV', ['EXTDEVICEMODE', 'DEVICEMODE', 'DEVICECAPABILITIES', 'OpenPrinterA', 'StartDocPrinterA',
    'StartPagePrinter', 'EndPagePrinter', 'EndDocPrinter', 'ClosePrinter', 'WritePrinter', 'DeletePrinter',
    'GetPrinterDriverDirectoryA', 'AddPrinterA', 'AddPrinterDriverA', 'AddPortExA']);
const media = [...new Set(Array.from(read('wmmedia.c').matchAll(/GET_MULTIMEDIA_API\(\s*"([^"]+)"/g), match => match[1]))].sort();
assert.deepEqual(media, ['WOW32DriverCallback', 'WOW32ResolveMultiMediaHandle']);
checkNames('WINMM.DLL', media);
console.log('WOW32_DYNAMIC_HOST_SURFACE_OK');
