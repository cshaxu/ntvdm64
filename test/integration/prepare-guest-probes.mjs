import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildFixture, cmdLine, fixtureOptions, repo, runOwned, writeJson } from '../support/fixture-process.mjs';

const mode = process.argv[2];
assert(['win16', 'win31', 'wow-app'].includes(mode), 'Expected win16, win31 or wow-app');
const { OutputRoot, Name, Listing = 'probe.lst', WindowsProbeImage } = fixtureOptions(
    mode === 'win31' ? ['OutputRoot'] : ['OutputRoot', 'Name'],
    mode === 'win16' ? ['Listing'] : (mode === 'win31' ? ['WindowsProbeImage'] : []), process.argv.slice(3));
const out = fs.realpathSync(OutputRoot);
const relative = path.relative(process.env.NTVDM_TEMP, out);
assert(relative && !path.isAbsolute(relative) && !relative.split(path.sep).some(part =>
    ['..', '.ninja', '.ccache', '.tools'].includes(part.toLowerCase())), 'Expected a disposable build output root');
const names = ['PDCANCEL', 'PDGPROBE', 'RAWPROBE', 'THPROBE', 'WOACALL', 'DISCOVER', 'DCPROBE', 'DLGPROBE', 'CDLPROBE'];
const probe = Name?.toUpperCase();
if (mode === 'win16') {
    assert(names.includes(probe), 'Unknown Win16 probe: ' + Name);
    assert(/^[A-Za-z0-9_-]+\.lst$/i.test(Listing), 'Expected a listing filename');
}
if (mode === 'wow-app') assert(['sol-gameplay', 'sol-options', 'write-lifecycle'].includes(Name), 'Unknown WOW probe: ' + Name);
const arch = mode === 'win31' ? 'x64' : 'x86';
const target = mode === 'wow-app' ? 'wow-' + Name
    : mode === 'win16' ? (probe === 'DISCOVER' ? 'win16-discovery' : 'win16-probes')
    : (WindowsProbeImage ? 'win31-external' : 'win31-startup');
const label = mode === 'wow-app' ? 'compile' : 'assemble';
const result = await buildFixture([arch, target], {
    stdout: path.join(out, label + '.txt'), stderr: path.join(out, label + '.stderr.txt')
});
writeJson(path.join(out, 'producer.json'), { ...result, command: 'tools/build-fixtures.cmd', arguments: [arch, target] });
fs.writeFileSync(path.join(out, mode === 'win16' ? 'producer.exit' : 'producer.exit.txt'), String(result.exit) + '\n');
assert.equal(result.exit, 0, 'Guest probe producer failed');
if (mode === 'wow-app') {
    fs.copyFileSync(path.join(repo, 'build/.ninja/fixtures-x86', target + '.exe'),
        path.join(out, 'probe.exe'), fs.constants.COPYFILE_EXCL);
} else if (mode === 'win16') {
    const cache = path.join(repo, 'build/.ninja/fixtures-x86');
    const images = path.join(cache, 'guest-probes/win16');
    fs.copyFileSync(path.join(images, probe + '.EXE'), path.join(out, probe + '.EXE'));
    fs.copyFileSync(path.join(images, probe + '.lst'), path.join(out, Listing));
    if (probe === 'DISCOVER') fs.copyFileSync(path.join(cache, 'wow-discovery-peer.exe'), path.join(out, 'peer.exe'));
} else if (mode === 'win31') {
    const cache = path.join(repo, 'build/.ninja/fixtures-x64/guest-probes/win31-matrix');
    const windows = WindowsProbeImage ?? path.join(cache, 'W31CHECK.EXE');
    const copy = cmdLine(path.join(repo, 'test/integration/setup/prepare-test-inputs.cmd'),
        [out, windows, 'W31CHECK.EXE', path.join(repo, 'assets/test/W31DOS.COM'), 'W31DOS.COM']);
    const copied = await runOwned(process.env.ComSpec || 'cmd.exe', ['/d', '/v:off', '/s', '/c', copy], {
        stdout: path.join(out, 'prepared-inputs.txt'), stderr: path.join(out, 'prepared-inputs.stderr.txt'),
        windowsVerbatimArguments: true, timeout: 10000
    });
    assert.equal(copied.exit, 0, 'Win31 witness input preparation failed');
}
