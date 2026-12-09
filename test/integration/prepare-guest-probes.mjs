import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { cmdLine, fixtureOptions, repo, runOwned, writeJson } from '../support/fixture-process.mjs';

const mode = process.argv[2];
assert(['win16', 'win31', 'wow-app'].includes(mode), 'Expected win16, win31 or wow-app');
const { OutputRoot, Name, Listing = 'probe.lst', WindowsProbeImage } = fixtureOptions(
    mode === 'win31' ? ['OutputRoot'] : ['OutputRoot', 'Name'],
    mode === 'win16' ? ['Listing'] : (mode === 'win31' ? ['WindowsProbeImage'] : []), process.argv.slice(3));
const out = fs.realpathSync(OutputRoot);
const relative = path.relative(fs.realpathSync(path.join(repo, 'build')), out);
assert(relative && !path.isAbsolute(relative) && !relative.split(path.sep).some(part =>
    ['..', '.ninja', '.ccache', '.tools'].includes(part.toLowerCase())), 'Expected a disposable build output root');
const names = ['PDCANCEL', 'PDGPROBE', 'RAWPROBE', 'THPROBE', 'WOACALL', 'DISCOVER', 'DCPROBE', 'DLGPROBE', 'CDLPROBE'];
const probe = Name?.toUpperCase();
if (mode === 'win16') {
    assert(names.includes(probe), 'Unknown Win16 probe: ' + Name);
    assert(/^[A-Za-z0-9_-]+\.lst$/i.test(Listing), 'Expected a listing filename');
}
function runCmd(script, args, name, timeout) {
    return runOwned(process.env.ComSpec || 'cmd.exe', ['/d', '/v:off', '/s', '/c', cmdLine(path.join(repo, script), args)], {
        stdout: path.join(out, name + '.txt'), stderr: path.join(out, name + '.stderr.txt'),
        timeout, windowsVerbatimArguments: true
    });
}
if (mode === 'wow-app') assert(['sol-gameplay', 'sol-options', 'write-lifecycle'].includes(Name), 'Unknown WOW probe: ' + Name);
const arch = mode === 'win16' ? 'x86' : 'x64';
const target = mode === 'win16' ? (probe === 'DISCOVER' ? 'win16-discovery' : 'win16-probes')
    : (WindowsProbeImage ? 'win31-dosonly' : 'win31-matrix');
const timeout = mode === 'win16' ? 300000 : 120000;
const builder = mode === 'wow-app' ? 'test/integration/setup/build-wow-app-probe.cmd' : 'tools/build-fixtures.cmd';
const inputs = mode === 'wow-app' ? [Name, out] : [arch, target];
const result = await runCmd(builder, inputs, mode === 'wow-app' ? 'compile' : 'assemble', timeout);
writeJson(path.join(out, 'producer.json'), { ...result, command: builder, arguments: inputs, timeout });
fs.writeFileSync(path.join(out, mode === 'win16' ? 'producer.exit' : 'producer.exit.txt'), String(result.exit) + '\n');
assert.equal(result.exit, 0, 'Guest probe producer failed');
if (mode === 'win16') {
    const cache = path.join(repo, 'build/.ninja/fixtures-x86');
    const images = path.join(cache, 'guest-probes/win16');
    fs.copyFileSync(path.join(images, probe + '.EXE'), path.join(out, probe + '.EXE'));
    fs.copyFileSync(path.join(images, probe + '.lst'), path.join(out, Listing));
    if (probe === 'DISCOVER') fs.copyFileSync(path.join(cache, 'wow-discovery-peer.exe'), path.join(out, 'peer.exe'));
} else if (mode === 'win31') {
    const binder = await runCmd(builder, ['x64', 'win31-probe-paths'], 'path-binder', 120000);
    assert.equal(binder.exit, 0, 'Win31 path binder build failed');
    const cache = path.join(repo, 'build/.ninja/fixtures-x64/guest-probes/win31-matrix');
    const windows = WindowsProbeImage ?? path.join(cache, 'W31CHECK.EXE');
    const copied = await runCmd('test/integration/setup/prepare-test-inputs.cmd', [out, windows, 'W31CHECK.EXE',
        path.join(cache, 'W31DOS.COM'), 'W31DOS.COM'], 'prepared-inputs', 10000);
    assert.equal(copied.exit, 0, 'Win31 witness input preparation failed');
}
