import {addonPath} from '../../../support/release-path.mjs';
import assert from 'node:assert/strict';
import { spawn } from '../../../support/integration-process.mjs';
import { once } from 'node:events';
import fs from 'node:fs';
import path from 'node:path';
import { setTimeout as delay } from 'node:timers/promises';
import { buildFixture, cmdLine, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../../../support/fixture-process.mjs';

const { RunRoot, BuildRoot = 'build/.ninja/addon' } = fixtureOptions(['RunRoot'], ['BuildRoot']);
const root = freshEvidence('RunRoot', ['--run-root', path.resolve(repo, RunRoot)]);
const cache = fs.realpathSync(path.resolve(repo, BuildRoot));
const release = path.join(repo, 'assets/release');
const readJson = file => JSON.parse(fs.readFileSync(file, 'utf8'));
function inventory(dir) {
    const rows = type => {
        const data = readJson(path.join(dir,'addon.' + type,'manifest.json'));
        assert.equal(data.schema,1);
        return data.drivers ?? data.utilities;
    };
    return {drivers:[...rows('drivers'),...rows('vdmboot')],utilities:rows('tools')};
}
const prior = inventory(release);
const output = path.join(root, 'publication'), build = path.join(root, 'producer');
const aliases = ['MOUSE101.DRV', 'MOUSE30.DRV', 'MOUSE31.DRV', 'MOUSE203.DRV', 'RMMCOMP.386', 'PATH31.EXE', 'PATH95.EXE', 'IOSCMP95.SYS',
    'COMPAT95.SYS', 'RMMCMP95.386', 'IOSCMP95.386', 'PDBCMP95.386', 'FATCMP95.SYS', 'FATCMP95.DLL', 'LFNCMP95.386', 'LFNCMP95.DLL', 'TMRCMP98.386', 'TMRCMP98.DLL'];

const logs = [];

function copy(from, to) {
    fs.copyFileSync(from, to, fs.constants.COPYFILE_EXCL);
}
function filesIn(directory) {
    return fs.readdirSync(directory, { recursive:true }).filter(entry => fs.statSync(path.join(directory,entry)).isFile()).sort();
}
function snapshot(directory) {
    return Object.fromEntries(filesIn(directory).map(name => [name, hashFile(path.join(directory, name))]));
}
function sourceHash(file) {
    const input = fs.realpathSync(path.resolve(repo, file));
    const relative = path.relative(repo, input);
    assert(relative && !path.isAbsolute(relative) && relative.split(path.sep)[0] !== '..', 'Unexpected source path');
    return hashFile(input).toLowerCase();
}

const boundary = await runOwned(process.execPath, [path.join(repo, 'test/integration/tools/build/Test-PublicationBoundary.mjs'),
    '--output', path.join(root, 'boundary')], { stdout: path.join(root, 'boundary.log'), timeout: 300000 });
assert.equal(boundary.exit, 0, 'Publication boundary failed');
fs.mkdirSync(output);
fs.mkdirSync(build);
for (const dir of ['addon.tools','addon.drivers','addon.vdmboot']) fs.cpSync(path.join(release,dir),path.join(output,dir),{recursive:true});
for (const alias of aliases) fs.writeFileSync(path.join(output, alias), 'superseded test image', { flag: 'wx' });

// Replay the generated publisher using a disposable copy of the build receipts.
const verifier = path.join(build, 'verify-inputs.cmake');
copy(path.join(cache, 'verify-inputs.cmake'), verifier);
const publisher = path.join(build, 'publish-addons.cmd');
const recipe = fs.readFileSync(path.join(cache, 'publish-addons.cmd'), 'utf8');
const selected = [...recipe.matchAll(/^call :(driver|utility) ([a-z0-9-]+) ([a-z0-9_.-]+)/gim)];
assert.equal(selected.length, prior.utilities.length + prior.drivers.length, 'Generated publisher coverage differs');
for (const [, kind, name, file] of selected) {
    const dir = path.join(build, name);
    fs.mkdirSync(dir);
    const files = kind === 'driver'
        ? [file, 'source-inputs.json', 'build.inputs.json', 'build.sha256', 'release-candidate.json', 'release-entry.json']
        : [file, 'release-utility.json'];
    for (const leaf of files) copy(path.join(cache, name, leaf), path.join(dir, leaf));
}
const localRecipe = recipe.replace(/^set "build=[^"\r\n]+"\r?$/m, () => 'set "build=' + build + '"\r');
assert.notEqual(localRecipe, recipe, 'No publisher build path replaced');
fs.writeFileSync(publisher, localRecipe);

async function publish(name, status, destination = output) {
    const log = path.join(root, name + '.log');
    const result = await runOwned(process.env.ComSpec || 'cmd.exe',
        ['/d', '/v:off', '/s', '/c', cmdLine(publisher, [destination])],
        { stdout: log, windowsVerbatimArguments: true, timeout: 120000 });
    if (status === undefined) assert.notEqual(result.exit, 0, 'Unexpected successful publication: ' + log);
    else assert.equal(result.exit, status, 'Unexpected publication exit: ' + log);
    assert(!fs.existsSync(path.join(destination, '.ntvdm64-publication')), 'Unfinished transaction: ' + log);
    logs.push({ name, exit: result.exit });
}

function normalized(value, key = '') {
    if (Array.isArray(value)) return value.map(item => normalized(item));
    if (value && typeof value === 'object') {
        return Object.fromEntries(Object.entries(value).map(([name, item]) => [name, normalized(item, name)]));
    }
    return typeof value === 'string' && /sha256$/i.test(key) ? value.toLowerCase() : value;
}

await publish('publication', 0);
const current = inventory(output);

assert.equal(current.utilities.length, prior.utilities.length);
assert.deepEqual(current.drivers.map(dr => dr.id).sort(), prior.drivers.map(dr => dr.id).sort());
for (const alias of aliases) assert(!fs.existsSync(path.join(output, alias)), 'Retired name remains: ' + alias);
for (const before of prior.drivers) {
    const expected = structuredClone(before);
    const actual = current.drivers.find(row => row.id === before.id);
    expected.sourceSha256 = sourceHash(before.source);
    expected.sha256 = actual.sha256;
    let changed = before.sourceSha256.toLowerCase() !== expected.sourceSha256 || before.sha256.toLowerCase() !== actual.sha256.toLowerCase();
    for (const source of expected.sources ?? []) {
        const hash = sourceHash(source.path ?? path.join(path.dirname(before.source), source.name));
        if (hash !== source.sha256.toLowerCase()) changed = true;
        source.sha256 = hash;
    }
    for (const tool of expected.tools ?? []) {
        if (!tool.path.startsWith('build/.tools/openwatcom/')) continue;
        tool.path = path.join(process.env.NTVDM_TEMP, tool.path.slice('build/'.length)).replaceAll('\\', '/');
        assert.equal(hashFile(tool.path).toLowerCase(), tool.sha256.toLowerCase());
        changed = true;
    }
    if (changed) {
        expected.acceptance = 'candidate';
        delete expected.evidence;
        delete expected.verifiedScope;
    }
    assert.deepEqual(normalized(actual), normalized(expected), 'Driver metadata differs: ' + before.id);
}
for (const row of [...current.drivers, ...current.utilities])
    assert.equal(hashFile(addonPath(output,row.file)).toLowerCase(), row.sha256.toLowerCase());
assert.deepEqual(current.utilities.map(row => row.id).sort(), prior.utilities.map(row => row.id).sort());
for (const row of current.utilities) {
    assert.equal(sourceHash(row.source), row.sourceSha256.toLowerCase());
    assert.equal(hashFile(path.join(build, row.id, row.file)).toLowerCase(), row.sha256.toLowerCase());
    const known = prior.utilities.find(before => before.id === row.id);
    assert.deepEqual(row.sources.map(input => input.path).sort(), known.sources.map(input => input.path).sort());
    for (const input of row.sources) assert.equal(sourceHash(input.path), input.sha256.toLowerCase());
}

const before = snapshot(output);
const verifierBytes = fs.readFileSync(verifier);
const testInput = path.join(root, 'input-under-test.h');
const checks = [...verifierBytes.toString('utf8').matchAll(/^check_input\(\[==\[(.*)\]==\] ([0-9a-f]{64})\)$/gm)];
const expected = new Map(current.utilities.flatMap(row => row.sources.map(input =>
    [path.join(repo, input.path).replaceAll('\\', '/'), input.sha256.toLowerCase()])));
assert.equal(checks.length, expected.size);
assert.deepEqual(new Map(checks.map(([, file, hash]) => [file, hash])), expected);
const substituted = verifierBytes.toString('utf8').replace(
    path.join(repo, 'src/compat/runtime/storage_interface.h').replaceAll('\\', '/'), () => testInput.replaceAll('\\', '/'));
assert.notEqual(substituted, verifierBytes.toString('utf8'), 'Generated source closure lacked the expected shared header');
try {
    fs.writeFileSync(verifier, substituted);
    await publish('reject-missing-input');
    assert.deepEqual(snapshot(output), before);
    fs.writeFileSync(testInput, 'changed owned test header', { flag: 'wx' });
    await publish('reject-changed-input');
    assert.deepEqual(snapshot(output), before);
} finally {
    fs.writeFileSync(verifier, verifierBytes);
}

const image = path.join(build, 'mouse/MOUSE.DRV'), receipt = path.join(build, 'mouse/build.sha256');
const imageBytes = fs.readFileSync(image), receiptBytes = fs.readFileSync(receipt);
try {
    const altered = Buffer.from(imageBytes);
    altered[altered.length - 1] ^= 1;
    fs.writeFileSync(image, altered);
    await publish('reject-bad-receipt');
    assert.deepEqual(snapshot(output), before);
    fs.writeFileSync(receipt, hashFile(image) + '\r\n');
    await publish('changed-driver', 0);
    const candidate = inventory(output).drivers.find(driver => driver.id === 'mouse');
    assert.equal(candidate.acceptance, 'candidate');
    assert(!Object.hasOwn(candidate, 'evidence') && !Object.hasOwn(candidate, 'verifiedScope'));
    assert.equal(candidate.sha256.toUpperCase(), hashFile(image));
} finally {
    fs.writeFileSync(image, imageBytes);
    fs.writeFileSync(receipt, receiptBytes);
}
await publish('fresh-output', 0, path.join(root, 'absent'));

const lockBuild = await buildFixture(['x64', 'addon-publication-file-lock'], { stdout: path.join(root, 'lock-build.log') });
assert.equal(lockBuild.exit, 0, 'Native file lock fixture failed to build');
const locker = path.join(repo, 'build/.ninja/fixtures-x64/addon-publication-file-lock.exe');
async function withReadLock(file, action) {
    const child = spawn(locker, [file], { stdio: ['pipe','pipe','ignore'] });
    const closed = once(child, 'close');
    let timer;
    try {
        await Promise.race([
            once(child.stdout, 'data').then(([data]) => assert.equal(data.toString().trim(), 'LOCKED')),
            closed.then(([exit]) => { throw new Error('File lock exited before readiness: ' + exit); }),
            new Promise((_, reject) => { timer = setTimeout(() => reject(new Error('Native lock readiness timeout')), 5000); })
        ]);
        await action();
    } finally {
        clearTimeout(timer);
        child.stdin.end();
        const code = await Promise.race([closed.then(([exit]) => exit), delay(5000, null, { ref: false })]);
        if (code === null) {
            child.kill();
            await closed;
            throw new Error('Native file lock did not release');
        }
        assert.equal(code, 0);
    }
}

const alias = path.join(output, 'MOUSE30.DRV');
fs.writeFileSync(alias, 'locked superseded fixture', { flag: 'wx' });
const locked = snapshot(output);
await withReadLock(alias, () => publish('reject-locked-alias'));
assert.deepEqual(snapshot(output), locked, 'Locked alias rollback');
await publish('recover-after-alias', 0);
assert(!fs.existsSync(alias));
// Unchanged destinations are skipped. Force a real replacement of the locked copy.
fs.appendFileSync(addonPath(output,'HASH.EXE'), 'obsolete fixture');
const restored = snapshot(output);
await withReadLock(addonPath(output,'HASH.EXE'), () => publish('reject-locked-destination'));
assert.deepEqual(snapshot(output), restored, 'Locked destination rollback');
assert.deepEqual(inventory(release), prior, 'Release manifest changed');
writeJson(path.join(root, 'result.json'), { result: 'pass', utilities: current.utilities.length, drivers: current.drivers.length,
    retiredAliases: aliases.length, cases: logs, boundary: readJson(path.join(root, 'boundary/result.json')) });
console.log('PASS addon publication, input receipts, stale qualification, and locked destination controls');
