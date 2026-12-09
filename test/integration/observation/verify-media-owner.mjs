import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildFixture, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../../support/fixture-process.mjs';

const { OriginalRoot, OutputRoot } = fixtureOptions(['OriginalRoot', 'OutputRoot']);
const original = fs.realpathSync(OriginalRoot);
const out = freshEvidence('OutputRoot', ['--output-root', OutputRoot]);
const build = await buildFixture(['x86', 'media-owner', original], {
    stdout: path.join(out, 'build.stdout'), stderr: path.join(out, 'build.stderr')
});
writeJson(path.join(out, 'build.owner.json'), build);
assert.equal(build.exit, 0, 'Media owner fixture build failed');

const cache = path.join(repo, 'build/.ninja/fixtures-x86');
const rows = [];
for (const [name, source, exit, marker] of [
    ['current', path.join(repo, 'src/mvdm-host'), 0, 'S37_DEM_MEDIA_PADDING_LABEL_CANARY_FAILURE_OK'],
    ['original', original, 1, 'S37_MEDIA_FAIL line=42']
]) {
    const dir = path.join(out, name);
    fs.mkdirSync(dir);
    for (const component of ['dem-media-body.inc', 'dem-media-type.inc']) {
        fs.copyFileSync(path.join(cache, 'media-owner', name, component), path.join(dir, component));
    }
    const image = path.join(dir, 'media.exe');
    fs.copyFileSync(path.join(cache, 'media-owner-' + name + '.exe'), image);
    const stdout = path.join(dir, 'run.stdout');
    const result = await runOwned(image, [], { cwd: dir, stdout, stderr: path.join(dir, 'run.stderr'), timeout: 120000 });
    writeJson(path.join(dir, 'run.owner.json'), result);
    fs.writeFileSync(path.join(dir, 'run.exit'), result.exit + '\n');
    const output = fs.readFileSync(stdout, 'utf8').trim();
    assert(result.exit === exit && output.includes(marker), 'Incorrect owner fixture witness: ' + name);
    rows.push({ case: name, exit, output, source_sha256: hashFile(path.join(source, 'dos/dem/demgset.c')),
        type_sha256: hashFile(path.join(source, 'dos/dem/dosdef.h')) });
}
writeJson(path.join(out, 'result.json'), { scope: 'Extracted source owners with a mocked volume query',
    fixture_sha256: hashFile(path.join(repo, 'test/mvdm-host/dos/dem/oemuni_media_fixture.c')), cases: rows });
console.log('PASS media owner and original overwritten-label control');
