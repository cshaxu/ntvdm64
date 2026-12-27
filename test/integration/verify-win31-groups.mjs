import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../support/fixture-process.mjs';

const { Suite, BuildRoot, InstallRoot, FixtureRoot, Grp } = fixtureOptions(['Suite', 'BuildRoot'],
    ['InstallRoot', 'FixtureRoot', 'Grp']);
assert(Suite === 'profile' || Suite === 'format', 'Expected profile or format');
const source = fs.realpathSync(Suite === 'profile' ? InstallRoot : FixtureRoot);
const grp = fs.realpathSync(Grp ?? path.join(repo, 'assets/release/GRP.EXE'));
const out = freshEvidence('BuildRoot', ['--build-root', BuildRoot]);
async function run(name, args, rejected = false) {
    const stdout = path.join(out, name + '.txt');
    const run = await runOwned(grp, args, { stdout, stderr: path.join(out, name + '.err'), timeout: 15000 });
    assert.equal(run.exit === 0, !rejected, 'Unexpected result for ' + name);
    return fs.readFileSync(stdout, 'utf8').trim();
}
const result = { suite: Suite, toolSha256: hashFile(grp) };
if (Suite === 'profile') {
    const profile = fs.readFileSync(path.join(source, 'PROGMAN.INI'));
    const text = new TextDecoder('windows-1252').decode(profile);
    const section = /^\s*\[groups\]\s*\r?\n([\s\S]*?)(?=^\s*\[|(?![\s\S]))/im.exec(text);
    const entries = [...(section?.[1] ?? '').matchAll(/^\s*group\d+\s*=\s*([^\r\n]+)/gim)];
    assert(entries.length, 'PROGMAN.INI has no program group entries');
    for (const [index, [, entry]] of entries.entries()) {
        const name = entry.trim().replace(/^"+|"+$/g, '');
        // Resolve the installed DOS C: inside the mapped copy, never on the host.
        const local = /^C:\\WINDOWS\\([^\\/:]+\.grp)$/i.exec(name);
        assert(local || !/^C:/i.test(name), 'Unexpected DOS group path: ' + name);
        const file = local ? path.join(source, local[1]) : path.resolve(source, name);
        assert.equal(path.dirname(fs.realpathSync(file)).toLowerCase(), source.toLowerCase(), 'Group outside the owned installation');
        assert.equal(path.extname(file).toLowerCase(), '.grp', 'Invalid program group file');
        assert(fs.statSync(file).isFile(), 'Missing group file: ' + name);
        await run('group-' + index, ['show', file]);
    }
    result.groups = entries.length;
} else {
    const original = path.join(source, 'MAIN.GRP');
    const file = path.join(out, 'MAIN.GRP');
    fs.copyFileSync(original, file);
    const bytes = fs.readFileSync(file);
    const before = bytes.readUInt16LE(6);
    const suffix = bytes.subarray(before);
    const rows = (await run('show', ['show', file])).split(/\r?\n/);
    const items = rows.map(row => /^ITEM([1-9]\d*)=(.*)$/.exec(row)).filter(row =>
        row && path.basename(row[2]).toUpperCase() === 'WINFILE.EXE');
    assert.equal(items.length, 1, 'Expected one WINFILE.EXE item');
    const index = items[0][1];
    const program = path.join(out, 'WINFILE.EXE');
    await run('set', ['set', file, index, 'program', program]);
    assert.equal((await run('get', ['get', file, index, 'program'])).toLowerCase(), program.toLowerCase());
    const updated = fs.readFileSync(file);
    const after = updated.readUInt16LE(6);
    assert(after > before, 'Edited item did not make room before tag records');
    const updatedTag = updated.subarray(after);
    if (!suffix.length) assert.equal(updatedTag.length, 0, 'Tagless group acquired extra data');
    else {
        assert(suffix.length >= 6 && updatedTag.length >= 6);
        assert.deepEqual(updatedTag.subarray(0, 4), suffix.subarray(0, 4));
        if (suffix.readUInt16LE(0) === 0x8000) {
            assert(suffix.length >= 10 && updatedTag.length >= 10);
            assert.deepEqual(updatedTag.subarray(0, 10), suffix.subarray(0, 10));
        }
    }
    let checksum = 0;
    for (let offset = 0; offset + 1 < updated.length; offset += 2) checksum = (checksum + updated.readUInt16LE(offset)) & 0xffff;
    assert.equal(checksum, 0, 'Edited group checksum differs');
    const invalid = path.join(out, 'INVALID.GRP');
    updated[0] = 0;
    fs.writeFileSync(invalid, updated);
    await run('invalid', ['show', invalid], true);
    result.originalTagBytes = suffix.length;
}
writeJson(path.join(out, 'result.json'), result);
console.log('PASS Windows 3.1 program group ' + Suite);
