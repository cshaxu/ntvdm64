import assert from 'node:assert/strict';
import { spawnSync } from '../../../support/integration-process.mjs';
import fs from 'node:fs';
import path from 'node:path';
import { cmdLine, fixtureOptions, freshEvidence, repo } from '../../../support/fixture-process.mjs';

const options = fixtureOptions(['Tool', 'Out']);
const tool = fs.realpathSync(options.Tool);
const out = freshEvidence('Out', ['--out', options.Out]);
const at = name => path.join(out, name);
const read = file => fs.readFileSync(file);
const policy = path.join(repo, 'tools/common/DRVCFG.CMD');

function check(file, expected, encoding = 'latin1') {
    assert.deepEqual(read(file), Buffer.from(expected, encoding), file);
}

function fixture(name, content, encoding = 'latin1') {
    const file = at(name + '.ini');
    fs.writeFileSync(file, content, encoding);
    return file;
}

function drivers(source, name, action, selection, status = 0) {
    const output = at(name + '.ini');
    const args = [source, output, tool, action, 'O:\\fixture', selection];
    const result = spawnSync(process.env.ComSpec || 'cmd.exe',
        ['/d', '/v:off', '/s', '/c', cmdLine(policy, args)],
        { timeout: 30000, windowsVerbatimArguments: true });
    if (result.error) throw result.error;
    assert.equal(result.status, status, [policy, ...args, result.stderr].join(' '));
    return output;
}

const original = '; unrelated !%&\xe9\r\n[386Enh]\r\ndevice=other.386\r\n[tail]\nx=y';
const input = fixture('drivers', original);
const installed = drivers(input, 'drivers-installed', 'install', 'off=A.386;on=B.386');
const expected = original.replace('[386Enh]\r\n',
    '[386Enh]\r\n;device=O:\\fixture\\PATCH\\A.386\r\ndevice=O:\\fixture\\PATCH\\B.386\r\n');
check(installed, expected);
const selected = drivers(installed, 'drivers-selected', 'select', 'on=A.386;off=B.386');
check(selected, expected.replace(';device=O:\\fixture\\PATCH\\A.386', 'device=O:\\fixture\\PATCH\\A.386')
    .replace('device=O:\\fixture\\PATCH\\B.386', ';device=O:\\fixture\\PATCH\\B.386'));
check(drivers(selected, 'drivers-removed', 'remove', 'on=A.386;on=B.386'), original);
assert(!fs.existsSync(drivers(input, 'drivers-missing', 'select', 'on=A.386', 1)));

const duplicate = fixture('duplicate-drivers', '[386Enh]\r\ndevice=C:\\one\\A.386\r\ndevice=keep.386\r\n;device=C:\\two\\A.386\r\n');
check(drivers(duplicate, 'deduped', 'install', 'on=A.386'),
    '[386Enh]\r\ndevice=O:\\fixture\\PATCH\\A.386\r\ndevice=keep.386\r\n');
assert(!fs.existsSync(drivers(duplicate, 'duplicate-rejected', 'select', 'on=A.386', 1)));
assert(!fs.readdirSync(out).some(name => name.endsWith('.work')));
console.log('PASS driver installation, selection, removal and staging cleanup');
