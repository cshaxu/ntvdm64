import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, hashFile, repo, writeJson } from '../../support/fixture-process.mjs';

// The witness asserts the specific identity collision recorded by this experiment.
const { Run } = fixtureOptions([], ['Run']);
assert(Run === undefined || /^[A-Za-z0-9_-]+$/.test(Run), 'Invalid run label');
const base = path.join(process.env.NTVDM_TEMP, 'side-dos-identity');
const cases = Run ? ['dos1-' + Run, 'dos0-' + Run] : ['dos1-b', 'dos0-a'];
const hexFields = new Set(['psp', 'parent', 'env', 'cr0', 'cr3', 'linear', 'physical']);

const results = cases.map(name => {
    const folder = path.join(base, name);
    const file = leaf => path.join(folder, leaf);
    const [a, b] = ['A', 'B'].map(role => {
        const bytes = fs.readFileSync(file(role + '.RUN'));
        assert.equal(bytes.length, 5);
        assert.equal(bytes[0], role.charCodeAt());
        assert(bytes.equals(fs.readFileSync(file(role + '.END'))), 'Mismatched END witness: ' + role);
        return { psp: bytes.readUInt16LE(1), vm: bytes.readUInt16LE(3) };
    });
    assert.equal(a.psp, b.psp);
    assert.notEqual(a.vm, b.vm);
    const rows = fs.readFileSync(file('after-b-events.log'), 'utf8').trimEnd().split(/\r?\n/).map(line => ({
        event: line.trim().split(/\s+/, 1)[0],
        ...Object.fromEntries([...line.matchAll(/(\w+)=(\w+)/g)]
            .map(([, key, value]) => [key, parseInt(value, hexFields.has(key) ? 16 : 10)]))
    })).filter(row => row.psp === a.psp);
    assert.equal(new Set(rows.map(row => row.pid)).size, 1);
    const created = rows.filter(row => row.event === 'create-after');
    const exited = rows.filter(row => row.event === 'exit-before');
    assert.equal(created.length, 2);
    assert.equal(exited.length, 2);
    const [first, second] = created;
    const [exitA, exitB] = exited;
    assert.notEqual(first.physical, second.physical);
    assert.equal(first.cr3, second.cr3);
    assert.equal(exitA.physical, first.physical);
    assert.equal(exitB.physical, second.physical);
    assert.equal(exitA.occurrence, second.occurrence);
    assert.notEqual(exitA.occurrence, first.occurrence);
    assert.equal(exitB.occurrence, 0);

    const hex = (value, width) => value.toString(16).toUpperCase().padStart(width, '0');
    const result = {
        case: name, worker: first.pid, guest_vm_a: a.vm, guest_vm_b: b.vm,
        psp: hex(a.psp, 4), cr3: hex(first.cr3, 8), physical_a: hex(first.physical, 8),
        physical_b: hex(second.physical, 8), occurrence_a: first.occurrence, occurrence_b: second.occurrence,
        exit_a_selected: exitA.occurrence, exit_b_selected: exitB.occurrence, observation_collision_proved: true
    };
    if (name.startsWith('dos0')) {
        const processes = leaf => {
            const parsed = JSON.parse(fs.readFileSync(file(leaf), 'utf8').replace(/^\uFEFF/, ''));
            return (Array.isArray(parsed) ? parsed : [parsed]).filter(process => process.ParentProcessId === first.pid);
        };
        const before = processes('both-run16.json');
        const after = processes('after-a-run16.json');
        assert.equal(before.length, 2);
        assert.equal(after.length, 1);
        assert(after[0].CommandLine.endsWith('A.com'));
        assert(before.some(process => process.CommandLine.endsWith('B.com')));
        result.wrong_run16_retirement_proved = true;
    }
    result.evidence_sha256 = Object.fromEntries(fs.readdirSync(folder, { withFileTypes: true })
        .filter(entry => entry.isFile() && ['.log', '.RUN', '.END', '.json'].includes(path.extname(entry.name)))
        .map(entry => [entry.name, hashFile(file(entry.name)).toLowerCase()]));
    return result;
});

writeJson(path.join(base, Run ? 'findings-' + Run + '.json' : 'findings.json'), results);
console.log(JSON.stringify(results, null, 2));
