import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { shortRoot, cmdLine, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../../support/fixture-process.mjs';

const { OutputRoot, Destination = path.join(shortRoot(), 'gpr') } = fixtureOptions(['OutputRoot'], ['Destination']);
const root = freshEvidence('OutputRoot', ['--output-root', path.resolve(repo, OutputRoot)]);
const dest = path.resolve(Destination), expectedRoot = shortRoot().toLowerCase();
assert.equal(path.dirname(dest).toLowerCase(), expectedRoot);
assert.equal(fs.realpathSync(path.dirname(dest)).toLowerCase(), expectedRoot);
assert(!fs.existsSync(dest), 'Guest probe directory already exists');
const source = 'O:/w31';
const ini = path.join(dest, 'test.ini');
const owner = path.join(dest, '.ntvdm64-guest-owner');
const candidate = path.join(root, 'path-rebase.candidate');
const cases = [];

async function execute(name, command, args) {
    const result = await runOwned(process.env.ComSpec || 'cmd.exe',
        ['/d', '/v:off', '/s', '/c', cmdLine(path.join(repo, 'test/integration/setup', command), args)],
        { stdout: path.join(root, name + '.log'), windowsVerbatimArguments: true, timeout: 30000 });
    cases.push({ name, exit: result.exit });
    return result.exit;
}

assert.equal(await execute('create', 'create-guest-probe.cmd', [dest, root]), 0);
try {
    fs.writeFileSync(ini, 'O:\\w31\\SYSTEM', { flag: 'wx' });
    const hash = hashFile(ini);
    assert.equal(await execute('missing-pif', 'rebase-guest-paths.cmd', [dest, source, root, '95']), 2);
    assert.equal(hashFile(ini), hash, 'Missing PIF changed input');
    fs.writeFileSync(candidate, 'owned sentinel', { flag: 'wx' });
    assert.notEqual(await execute('existing-candidate', 'rebase-guest-paths.cmd', [dest, source, root, '31']), 0);
    assert.equal(hashFile(ini), hash, 'Failed replacement changed input');
    assert.equal(fs.readFileSync(candidate, 'utf8'), 'owned sentinel');
    assert.match(fs.readFileSync(path.join(root, 'existing-candidate.log'), 'utf8'), /Path preparation failed: replace-text.*test\.ini/i);
} finally {
    // Only two fixture files are ever created. Refuse recursive cleanup here.
    assert.equal(fs.realpathSync(dest).toLowerCase(), dest.toLowerCase(), 'Guest fixture path changed');
    assert(fs.lstatSync(owner).isFile(), 'Guest fixture owner is not a file');
    assert.equal(fs.readFileSync(owner, 'utf8').trim().toLowerCase(), root.toLowerCase());
    assert(fs.readdirSync(dest).every(name => ['.ntvdm64-guest-owner', 'test.ini'].includes(name)), 'Unexpected files in guest fixture');
    if (fs.existsSync(ini)) {
        assert(fs.lstatSync(ini).isFile(), 'Guest fixture INI is not a file');
        fs.unlinkSync(ini);
    }
    fs.unlinkSync(owner);
    fs.rmdirSync(dest);
}
writeJson(path.join(root, 'result.json'), { result: 'pass', cases, destination: dest, removed: true });
console.log('PASS guest path preparation rejection and preservation');
