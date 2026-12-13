import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { bitmap, stream } from '../../../addon/tools-exe/winlogo/fixture.mjs';
import { cmdLine, freshEvidence, repo, runOwned } from '../../../support/fixture-process.mjs';

const root = freshEvidence('Output', process.argv.slice(2));
const bin = name => path.join(repo, 'assets/release', name);
const input = path.join(root, 'input');
const media = path.join(root, 'media');
fs.mkdirSync(input);
for (const name of ['MOUSE.DRV', 'COMMAND.COM']) fs.writeFileSync(path.join(input, name), Buffer.alloc(10));
fs.writeFileSync(path.join(input, 'LAYOUT.INF'), '[SourceDisksFiles]\r\nmouse.drv=1,,10\r\ncommand.com=1,,10\r\n');
const pack = await runOwned(bin('CAB.EXE'), ['pack', input, media], {
    timeout: 30000, stdout: path.join(root, 'pack.log'), stderr: path.join(root, 'pack.err')
});
assert.equal(pack.exit, 0);
const first = bitmap();
const second = bitmap(2);
const boot = path.join(media, 'WINBOOT.SYS');
const alternate = path.join(media, 'SULOGO.SYS');
async function prepare(name, expected, ok = true, source = media) {
    const work = path.join(root, name);
    const cmd = cmdLine(path.join(repo, 'tools/win95-setup/PREPARE-CABS.CMD'),
        [source, work, ...['CAB.EXE', 'MOUSE.DRV', 'INI.EXE', 'COMMAND.COM', 'winlogo.exe'].map(bin)]);
    const result = await runOwned(process.env.ComSpec, ['/d', '/v:off', '/s', '/c', cmd], {
        timeout: 30000, windowsVerbatimArguments: true,
        stdout: work + '.log', stderr: work + '.err'
    });
    assert.equal(result.exit === 0, ok, name);
    const file = path.join(work, 'LOGO.SYS');
    if (expected) assert(fs.readFileSync(file).equals(expected), name);
    else assert(!fs.existsSync(file), name);
}
await prepare('absent');
fs.writeFileSync(boot, 'No embedded image');
fs.writeFileSync(alternate, 'Truncated');
await prepare('invalid');
fs.writeFileSync(alternate, second);
await prepare('ignore-alternate');
fs.writeFileSync(boot, stream(Buffer.concat([Buffer.alloc(50000), first]), 1, false, true));
await prepare('embedded-cm', first);
fs.writeFileSync(boot, stream(first));
await prepare('embedded-ds', first);
// An existing owner backup must survive even when there is no PATCH yet.
const cabName = fs.readdirSync(media).find(n => /\.cab$/i.test(n));
const saved = fs.readFileSync(path.join(media, cabName));
const collision = path.join(media, cabName + '.BAK');
fs.writeFileSync(collision, 'owner file', {flag: 'wx'});
fs.writeFileSync(path.join(media, 'SETUP.EXE'), 'fixture');
const stdin = path.join(root, 'collision.in');
fs.writeFileSync(stdin, media + '\r\n');
const apply = cmdLine(path.join(repo, 'tools/win95-setup/APPLY.CMD'), []);
const refused = await runOwned(process.env.ComSpec, ['/d', '/v:off', '/s', '/c', apply], {
    timeout: 30000, windowsVerbatimArguments: true, stdin,
    stdout: stdin + '.log', stderr: stdin + '.err'
});
assert.equal(refused.exit, 4);
assert.match(fs.readFileSync(stdin + '.log', 'utf8'), /Preserve existing .*\.BAK/i);
assert.equal(fs.readFileSync(collision, 'ascii'), 'owner file');
assert(fs.readFileSync(path.join(media, cabName)).equals(saved));
assert(!fs.readdirSync(media).some(n => /^(PATCH$|CABWORK-)/i.test(n)));
fs.writeFileSync(path.join(media, 'bad.cab'), 'Not a cabinet or signed catalogue');
await prepare('bad-cab', null, false);
const stale = path.join(root, 'stale');

fs.writeFileSync(path.join(input, 'PREDRV.INF'), '[Setup.CABS.CRC]\r\n' + cabName + ',65536\r\n');
const badPack = await runOwned(bin('CAB.EXE'), ['pack', input, stale], {
    timeout: 30000, stdout: stale + '.log', stderr: stale + '.err'
});
assert.equal(badPack.exit, 0);
await prepare('bad-crc', null, false, stale);
assert.match(fs.readFileSync(path.join(root, 'bad-crc.log'), 'utf8'), /Source checksum mismatch/);
console.log('PASS absent, invalid, ignored alternate, embedded CM/DS, backup collision, malformed CAB and stale CRC');
