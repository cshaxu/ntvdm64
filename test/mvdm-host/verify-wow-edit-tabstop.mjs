import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildFixture, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../observation/fixture-process.mjs';

const { Object: requestedObject, Output = 'build/wow-edit-contracts' } = fixtureOptions([], ['Object', 'Output']);
const out = freshEvidence('Output', ['--output', path.resolve(repo, Output)]);
const build = await buildFixture(['x86', 'wow-edit-contracts'], { stdout: path.join(out, 'build.stdout.txt'),
    stderr: path.join(out, 'build.stderr.txt') });
writeJson(path.join(out, 'build.process.json'), build);
assert.equal(build.exit, 0, 'Native edit contracts build failed');
const native = path.join(repo, 'build/.ninja/msvc-x86-release/wow32');
const production = fs.realpathSync(fs.readFileSync(path.join(native, 'edit-production-object.txt'), 'utf8').trim());
if (requestedObject) assert.equal(fs.realpathSync(path.resolve(repo, requestedObject)).toLowerCase(), production.toLowerCase(),
    'Object must be the selected production wmsgem object');
writeJson(path.join(out, 'production-object.json'), { path: production, sha256: hashFile(production) });
const tabstop = path.join(out, 'test.exe');
const wordbreak = path.join(out, 'wordbreak.exe');
fs.copyFileSync(path.join(native, 'edit-tabstop.exe'), tabstop, fs.constants.COPYFILE_EXCL);
fs.copyFileSync(path.join(native, 'edit-wordbreak.exe'), wordbreak, fs.constants.COPYFILE_EXCL);

const rows = [];
async function check(name, executable, args) {
    const prefix = path.join(out, name);
    const stdout = prefix + '.stdout.txt';
    const result = await runOwned(executable, args, {
        cwd: repo, stdout, stderr: prefix + '.stderr.txt', timeout: 15000,
    });
    writeJson(prefix + '.process.json', { ...result, executable, args });
    fs.writeFileSync(prefix + '.exit.txt', String(result.exit) + '\n');
    rows.push({ case: name, exit: result.exit, output: fs.readFileSync(stdout, 'utf8').trimEnd() });
}
for (const count of ['0', '1', '-1']) {
    for (let mode = 0; mode < 8; mode++) {
        const args = [count, ...[2, 1, 0].map(bit => String((mode >> bit) & 1))];
        await check('tabstop-' + args.join('-'), tabstop, args);
    }
}
for (const name of ['zero', 'guest-ldt', 'guest-high', 'native-fail', 'native-success', 'native-cached']) {
    await check('wordbreak-' + name, wordbreak, [name]);
}
writeJson(path.join(out, 'results.json'), rows);
const failed = rows.filter(row => row.exit !== 0).length;
const summary = 'EDIT_TABSTOP cases=' + rows.length + ' failures=' + failed;
fs.writeFileSync(path.join(out, 'summary.txt'), summary + '\n');
console.log(summary);
assert.equal(failed, 0, 'Native tabstop or wordbreak case failed');
