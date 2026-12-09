import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { buildFixture, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../../support/fixture-process.mjs';

const { BuildRoot, WorkerBuildRoot } = fixtureOptions(['BuildRoot'], ['WorkerBuildRoot']);
const root = freshEvidence('BuildRoot', ['--build-root', path.resolve(repo, BuildRoot)]);
const worker = fs.realpathSync(path.resolve(repo, WorkerBuildRoot ?? 'build/.ninja/msvc-x86-release/worker'));
const units = ['c_div64', 'c_tlb', 'c_tsksw', 'c_xfer', 'c_xtrn', 'c_main', 'c_reg', 'zfrsrvd'];
const lines = file => fs.readFileSync(file, 'utf8').trim().split(/\r?\n/);
const hashInputs = inputs => inputs.map(file => ({ file, sha256: hashFile(file) }));
const cache = path.join(worker, 'diagnostics/ccpu-headers');
const objectPaths = () => lines(path.join(cache, 'objects.txt')).map(file => path.relative(worker, file).replaceAll('\\', '/'));
const objects = objectPaths();
assert.deepEqual(objects.map(file => path.basename(file)).sort(), units.map(unit => unit + '.c.obj').sort());
const before = hashInputs([...objects, ...units.map(unit => 'obj/ccpu/' + unit + '.obj'), 'original-ccpu386.lib', 'ntvdm.exe']
    .map(relative => path.join(worker, relative)));

async function observe(name, invoke) {
    const stdout = path.join(root, name + '.stdout.txt');
    const result = await invoke({ cwd: worker, stdout, stderr: path.join(root, name + '.stderr.txt'), timeout: 60000 });
    writeJson(path.join(root, name + '.process.json'), result);
    assert.equal(result.exit, 0, 'Failed CCPU observation: ' + name);
    return fs.readFileSync(stdout, 'utf8');
}

await observe('preprocess', options => buildFixture(['x86', 'ccpu-header-selection', worker], options));
assert.deepEqual(objectPaths(), objects, 'Preprocessing object selection changed');
const cmake = fs.readFileSync(path.join(worker, 'CMakeCache.txt'), 'utf8');
const ninja = /^CMAKE_MAKE_PROGRAM:[^=]+=(.+)$/m.exec(cmake)?.[1].trim();
assert(ninja, 'Worker cache has no Ninja path');
const ninjaTool = (name, args) => observe(name, options => runOwned(ninja, ['-t', name, ...args], options));
let commands = await ninjaTool('commands', ['ccpu-header-selection']);
const batchName = /^(CMakeFiles[\\/][^"\r\n ]+\.bat) [A-Za-z0-9]+$/.exec(commands.trim())?.[1];
const tools = [fileURLToPath(import.meta.url), path.join(worker, 'build.ninja'), ninja];
if (batchName) {
    const batch = path.join(worker, batchName);
    commands = fs.readFileSync(batch, 'utf8');
    tools.push(batch);
}
fs.writeFileSync(path.join(root, 'compiler-commands.txt'), commands);
assert.equal([...commands.matchAll(/\/P \/Fi/g)].length, units.length, 'Expected eight preprocessing commands');
assert.doesNotMatch(commands, /\b(python|powershell|pwsh|node|cscript|wscript)(\.exe)?\b/i);
const deps = await ninjaTool('deps', objects);
assert.equal([...deps.matchAll(/^.*: #deps .*\(VALID\)/gm)].length, units.length, 'Expected eight valid dependency records');

const records = lines(path.join(cache, 'profiles.tsv')).map(line => {
    const [unit, source, profile] = line.split('\t');
    assert(units.includes(unit) && source && /\/DCPU_40_STYLE\b/.test(profile) && /\/DSPC386\b/.test(profile),
        'Wrong CCPU compiler profile: ' + unit);
    const output = path.join(root, unit + '.i');
    fs.copyFileSync(path.join(cache, unit + '.i'), output, fs.constants.COPYFILE_EXCL);
    return { unit, source, profile, output, sha256: hashFile(output), bytes: fs.statSync(output).size };
});
assert.deepEqual(records.map(record => record.unit).sort(), [...units].sort());
assert.deepEqual(hashInputs(before.map(input => input.file)), before, 'Cached product inputs changed');
writeJson(path.join(root, 'cache-inputs.json'), before);
writeJson(path.join(root, 'tool-inputs.json'), hashInputs(tools));
writeJson(path.join(root, 'result.json'), { result: 'pass', units: records, productionChanged: false,
    scope: 'Selected compiler preprocessing and Ninja dependencies' });
console.log('PASS eight CCPU translation units; cached production inputs unchanged');
