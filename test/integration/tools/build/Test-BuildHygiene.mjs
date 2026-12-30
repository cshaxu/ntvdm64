import { cmake } from '../../../support/cmake.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { spawnSync } from '../../../support/integration-process.mjs';
import { clearBuildOutput } from '../../../../tools/build/Clear-BuildOutput.mjs';
import { stageDos } from '../../../../tools/build/stage-dos.mjs';
import { scratchDirectory, hashFile, repo } from '../../../support/fixture-process.mjs';

const args = process.argv.slice(2);
const cleanupOnly = args.length === 1 && /^--?cleanup-?only$/i.test(args[0]);
assert(cleanupOnly || !args.length, 'Expected --cleanup-only or no arguments');
const scratch = scratchDirectory('hygiene-check');
const relative = file => path.relative(file.startsWith(path.join(repo,'build') + path.sep) ? repo : process.env.NTVDM_TEMP, file).replaceAll(path.sep, '/');
const passed = [];
function check(condition, name) {
    assert(condition, name);
    passed.push(name);
    console.log('PASS ' + name);
}
function refuses(fn, pattern, name) {
    assert.throws(fn, pattern, name);
    check(true, name);
}
function owners(target) {
    const rows = clearBuildOutput({ target, inventory: true });
    return { targets: target.map(key => ({ path: key, owner: 'Build hygiene test',
        reason: 'test-owned output fixture', inventorySha256: rows.find(row => row.Path === key).InventorySha256 })),
    reviewedFiles: [] };
}
const first = scratchDirectory('slot', scratch);
const other = scratchDirectory('slot', scratch);
check(first !== other, 'occupied scratch slots are skipped');
fs.rmdirSync(first);
check(scratchDirectory('slot', scratch) === first, 'released scratch slots are reused');
fs.rmdirSync(first);
fs.rmdirSync(other);

const resolveRun = (id, action, expected) => {
    const result = spawnSync(cmake, ['-DRUN=' + id, '-DACTION=' + action, '-P',
        path.join(repo, 'tools/build/DeliveryRoot.cmake')], { cwd: scratch, encoding: 'utf8' });
    assert.equal(result.status, 0, result.stderr);
    check(result.stdout.includes(id + ' output: ' + expected), action + ' resolves ' + id + ' to ' + expected);
};
const original = path.join(scratch, 'scratch/current/delivery-0').replaceAll(path.sep,'/');
resolveRun('one', 'build', original);
resolveRun('one', 'test', original);
resolveRun('two', 'small', original.replace('delivery-0','standalone-units'));
check(fs.readFileSync(path.join(original,'run.txt'),'utf8') === 'one', 'standalone units preserve delivery ownership');
const receipt = path.join(original, 'published.txt');
fs.writeFileSync(receipt, 'preserve');
const conflict = spawnSync(cmake, ['-DRUN=next', '-DACTION=build', '-P',
    path.join(repo, 'tools/build/DeliveryRoot.cmake')], { cwd: scratch, encoding: 'utf8' });
check(conflict.status !== 0 && /Preserve occupied/.test(conflict.stderr) && fs.readFileSync(receipt, 'utf8') === 'preserve',
    'unreviewed publication blocks reuse without spilling to another slot');
const backup = path.join(original,'backup');
fs.mkdirSync(backup);
fs.writeFileSync(path.join(backup,'index.txt'), 'original');
resolveRun('candidate', 'build', original.replace('delivery-0','delivery-1'));
resolveRun('one', 'test', original);
assert.equal(fs.readFileSync(receipt,'utf8'), 'preserve');
assert.equal(fs.readFileSync(path.join(backup,'index.txt'),'utf8'), 'original');
fs.unlinkSync(path.join(backup,'index.txt'));
fs.rmdirSync(backup);
fs.unlinkSync(receipt);
fs.unlinkSync(path.join(original, 'run.txt'));
fs.rmdirSync(path.join(original));
resolveRun('three', 'build', original);
fs.mkdirSync(path.join(scratch, 'scratch/delivery-old'));
resolveRun('old', 'inspect', path.join(scratch,'scratch/delivery-old').replaceAll(path.sep,'/'));
fs.rmSync(path.join(scratch, 'scratch'), { recursive: true });

const safe = path.join(scratch, 'disposable');
const bad = path.join(scratch, 'sensitive');
const result = path.join(safe, 'result.txt');
const settings = path.join(bad, 'settings.ini');
const target = [relative(safe), relative(bad)];
fs.mkdirSync(safe);
fs.mkdirSync(bad);
fs.writeFileSync(result, 'generated test result');
fs.writeFileSync(settings, 'test-authored configuration');
const ownershipManifest = owners(target);
const flags = { ownershipManifest, apply: true, tasksExited: true };
refuses(() => clearBuildOutput({ checkResidual: true }), /Non-cache build residue/, 'residual inspection reports disposable output');
check(!clearBuildOutput({ target: target.slice(0, 1), ownershipManifest })[0].Applied && fs.existsSync(result),
    'default preview does not delete');
refuses(() => clearBuildOutput({ target, ...flags, tasksExited: false }), /tasks-exited/, 'apply requires owner attestation');
refuses(() => clearBuildOutput({ target, ...flags }), /needs exact hash review/, 'preflight protects unreviewed configuration');
check(fs.existsSync(result), 'later unsafe target leaves earlier target intact');
const unknown = path.join(safe, 'personal.txt');
fs.writeFileSync(unknown, 'unreviewed generated-looking content');
refuses(() => clearBuildOutput({ target: target.slice(0, 1), ...flags }), /membership or metadata changed/, 'unexpected files cannot inherit ownership');
fs.unlinkSync(unknown);
check(clearBuildOutput({ target: target.slice(1), inventory: true }).filter(row => row.Kind === 'ReviewRequired').length === 1,
    'inventory identifies the exact sensitive file');
for (const entry of ['build/../assets', 'C:/Windows', 'build/.ninja', 'build/.ninja/msvc-x86-release',
    'build/fixtures', 'build/Fixtures/vdmboot/95',
    'build/.ccache', 'build/.ccache/tmp', 'build/.tools', 'build/*', 'build/.ninja.', 'build/.ccache ']) {
    refuses(() => clearBuildOutput({ target: [entry], ownershipManifest }), /required|refused/, 'refuses unsafe path ' + entry);
}
refuses(() => clearBuildOutput({ target: [relative(scratch)], ownershipManifest }), /Unknown ownership/, 'refuses unknown ownership');
for (const [name, pattern] of [['.git', /Version-control data refused/], ['disk.img', /needs exact hash review/]]) {
    const fixture = path.join(safe, name);
    fs.writeFileSync(fixture, 'test-authored refusal fixture');
    refuses(() => clearBuildOutput({ target: target.slice(0, 1), ...flags }), pattern, 'refuses unreviewed ' + name);
    fs.unlinkSync(fixture);
}
const link = path.join(safe, 'junction');
fs.symlinkSync(bad, link, 'junction');
try {
    refuses(() => clearBuildOutput({ target: target.slice(0, 1), ...flags }), /Link\/junction refused/, 'refuses junction traversal');
} finally { fs.unlinkSync(link); }
check(fs.existsSync(settings), 'junction target remains intact');
ownershipManifest.reviewedFiles.push({ path: relative(settings), sha256: hashFile(settings), reason: 'test-owned data' });
const deleted = clearBuildOutput({ target, ...flags });
check(deleted.length === 2 && deleted.every(row => row.Applied) && !fs.existsSync(safe) && !fs.existsSync(bad),
    'reviewed generated targets are deleted');

if (!cleanupOnly) {
    const policy = path.join(repo, 'tools/build/BuildTree.cmake');
    const tree = path.join(repo, 'build/.ninja', path.basename(scratch));
    assert(!fs.existsSync(tree), 'Policy fixture prefix already exists');
    const foreign = path.join(scratch, 'foreign-cache');
    const env = { ...process.env, CCACHE_DIR: foreign, CCACHE_TEMPDIR: path.join(foreign, 'tmp'), CCACHE_MAXSIZE: '1M' };
    const ccache = spawnSync('where.exe', ['ccache.exe'], { encoding: 'utf8' });
    assert.equal(ccache.status, 0, 'Missing ccache.exe');
    const executable = ccache.stdout.trim().split(/\r?\n/)[0];
    const configure = (output, ...options) => spawnSync(cmake, ['-DNTVDM_BINARY_DIR=' + output,
        ...options, '-P', policy], { env, encoding: 'utf8' });
    const enabled = ['-DNTVDM_USE_CCACHE=ON', '-DNTVDM_CCACHE_EXECUTABLE=' + executable];
    try {
        const rejected = configure(path.join(scratch, 'outside-ninja'));
        check(rejected.status !== 0 && /strictly below/.test(rejected.stderr), 'native policy rejects outside-Ninja configuration');
        let result = configure(tree, ...enabled);
        check(result.status === 0, 'native policy accepts an unconfigured inside-Ninja prefix ' + result.stderr);
        const file = path.join(tree, 'compiler-command.txt');
        const command = fs.readFileSync(file, 'utf8').replaceAll('\\', '/');
        const root = repo.replaceAll('\\', '/');
        check(command === `"${executable.replaceAll('\\', '/')}" "cache_dir=${root}/build/.ccache" ` +
            `"temporary_dir=${root}/build/.ccache/tmp" "max_size=5G" cl.exe`,
            'direct launcher fixes cache settings despite caller environment');
        const hash = hashFile(file);
        const mtime = fs.statSync(file, { bigint: true }).mtimeNs;
        result = configure(tree, ...enabled);
        check(result.status === 0 && hashFile(file) === hash && fs.statSync(file, { bigint: true }).mtimeNs === mtime,
            'unchanged native cache command preserves bytes and time');
        result = configure(tree, '-DNTVDM_USE_CCACHE=OFF');
        check(result.status === 0 && fs.readFileSync(file, 'utf8') === 'cl.exe', 'cache-off removes the optional launcher');
    } finally {
        if (fs.existsSync(tree)) {
            const target = [relative(tree)];
            clearBuildOutput({ target, ownershipManifest: owners(target), tasksExited: true, apply: true });
        }
    }
    check(!fs.existsSync(tree), 'temporary policy prefix is removed');

    // DOS observations are assets. Varying a guest path must only affect the staged copy.
    const name = 'FULLKEY.COM', original = path.join(repo, 'assets/test/dos', name);
    const image = fs.readFileSync(original);
    const output = path.join(scratch, name);
    const limit = 'D:\\' + 'W'.repeat(97);
    try {
        stageDos(limit, scratch, name);
        check(fs.readFileSync(output).includes(limit + '\\PATCH\\FULL.RUN\0'),
            'DOS template accepts the full install slot');
        const short = 'D:\\WIN';
        stageDos(short, scratch, name);
        check(fs.readFileSync(output).includes(short + '\\PATCH\\FULL.RUN\0'),
            'shorter installation keeps the DOS filename and terminator');
        const last = fs.readFileSync(output);
        assert.throws(() => stageDos(limit + 'X', scratch, name), /Invalid DOS installation prefix/);
        check(last.equals(fs.readFileSync(output)) &&
            image.equals(fs.readFileSync(original)), 'overflow leaves both DOS images unchanged');
    } finally { fs.rmSync(output, { force: true }); }
}

fs.rmdirSync(scratch);
console.log('PASS ' + passed.length + ' build-hygiene assertions');
