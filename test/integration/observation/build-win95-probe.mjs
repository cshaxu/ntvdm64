import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildFixture, fixtureOptions, freshEvidence, hashFile, repo, writeJson } from '../../support/fixture-process.mjs';

const images = { loader: 'MENU95', menu: 'MENU95', dos_restart: 'DOSRET', bootlogo: 'DSP95' };
const { Kind, OutputRoot } = fixtureOptions(['Kind', 'OutputRoot']);
assert(Kind === 'all' || Object.hasOwn(images, Kind), 'Unknown Win95 probe kind');
const out = freshEvidence('OutputRoot', ['--output-root', OutputRoot]);
const build = await buildFixture(['x86', 'win95-probes'], {
    stdout: path.join(out, 'build.stdout'), stderr: path.join(out, 'build.stderr')
});
writeJson(path.join(out, 'build.owner.json'), build);
fs.writeFileSync(path.join(out, 'build.exit'), String(build.exit) + '\n');
assert.equal(build.exit, 0, 'Native Win95 probe build failed');

for (const kind of Kind === 'all' ? Object.keys(images) : [Kind]) {
    const destination = Kind === 'all' ? path.join(out, kind) : out;
    if (destination !== out) fs.mkdirSync(destination);
    const cache = path.join(repo, 'build/.ninja/fixtures-x86/win95-' + kind);
    const name = images[kind];
    for (const extension of ['.EXE', '.MAP']) {
        fs.copyFileSync(path.join(cache, name + extension), path.join(destination, name + extension));
    }
    const image = path.join(destination, name + '.EXE');
    const bytes = fs.readFileSync(image);
    const pe = bytes.readUInt32LE(60);
    assert.equal(bytes.toString('latin1', pe, pe + 4), 'PE\0\0', 'Expected PE image');
    assert.equal(bytes.readUInt16LE(pe + 4), 0x14c, 'Expected x86 test image');
    assert.equal(bytes.readUInt16LE(pe + 24), 0x10b, 'Expected PE32 optional header');
    for (const offset of [40, 48]) {
        assert.equal(bytes.readUInt32LE(pe + 24 + offset), 4, 'Wrong Win95 version metadata');
    }
    writeJson(path.join(destination, 'build.json'), {
        sha256: hashFile(image), source: hashFile(path.join(repo, 'test/integration/observation/win95_' + kind + '_probe.c')),
        role: 'independent Win95 ' + kind + ' diagnostic'
    });
    console.log('PASS Win95 ' + kind + ' probe build and PE metadata');
}
