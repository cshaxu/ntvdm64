import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { cmdLine, freshEvidence, hashFile, repo, runOwned, writeJson } from '../../../support/fixture-process.mjs';

const out = freshEvidence('RunRoot');
const marker = 'FATCMP95_BACKDATED_REBUILD';
const sourceDirectory = path.join(repo, 'src/addon/win95-drv');
const builder = path.join(repo, 'tools/build-addon.cmd');
const listing = path.join(repo, 'build/.ninja/addon/fatcmp95-sys/fatcmp95-sys.lst');
const timestamp = new Date('2000-01-01T00:00:00Z');
const sources = [['fatcmp95-sys/fatcmp95.asm', '\n; ' + marker + '\n'], ['fatcmp95-dll/fatcmp95.c', '\n/* ' + marker + ' */\n']]
    .map(([name, addition]) => {
        const input = path.join(sourceDirectory, name);
        const bytes = fs.readFileSync(input);
        const changed = Buffer.concat([bytes, Buffer.from(addition, 'ascii')]);
        const original = fs.statSync(input);
        assert(!bytes.includes(marker), 'Existing test marker in ' + input);
        return { input, bytes, changed, original, hash: hashFile(input) };
    });
const touched = [];

async function build(name) {
    const stdout = path.join(out, name + '-build.log');
    const result = await runOwned(process.env.ComSpec || 'cmd.exe',
        ['/d', '/v:off', '/s', '/c', cmdLine(builder, ['fatcmp95'])],
        { timeout: 300000, stdout, windowsVerbatimArguments: true });
    assert.equal(result.exit, 0, 'FATCMP95 producer failed: ' + stdout);
    return fs.readFileSync(stdout, 'utf8');
}

// This check requires exclusive access to these sources and the addon cache.
try {
    for (const source of sources) {
        assert.equal(hashFile(source.input), source.hash, 'Source changed before test');
        touched.push(source);
        fs.writeFileSync(source.input, source.changed);
        fs.utimesSync(source.input, source.original.atime, timestamp);
    }
    const log = await build('backdated');
    assert(fs.readFileSync(listing).includes(marker), 'NASM did not read the backdated source');
    assert.match(log, /Building C object.*fatcmp95-dll/i);
} finally {
    for (const source of touched) {
        const current = fs.readFileSync(source.input);
        assert(current.equals(source.changed) || current.equals(source.bytes), 'Unexpected concurrent source edit');
        fs.writeFileSync(source.input, source.bytes);
        fs.utimesSync(source.input, source.original.atime, source.original.mtime);
    }
    await build('restored');
    for (const source of sources) assert.equal(hashFile(source.input), source.hash, 'Original source was not restored');
}
assert(!fs.readFileSync(listing).includes(marker), 'Restored source did not rebuild the listing');
writeJson(path.join(out, 'result.json'), { asmRebuilt: true, cRecompiled: true, sourcesRestored: true, published: false });
console.log('PASS backdated ASM and C rebuilds and byte-identical source restoration');
