import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, repo } from '../../../support/fixture-process.mjs';
import { cli } from '../cli.mjs';

export async function winpath(argv, remaining) {
    const invoke = cli(remaining, 30000);
    const { OutputRoot, Tool } = fixtureOptions(['OutputRoot', 'Tool'], [], argv);
    const out = freshEvidence('OutputRoot', ['--output-root', path.resolve(repo, OutputRoot)]);
    const tool = fs.realpathSync(Tool);
    const cases = [];
    async function call(name, args, success) {
        const { exit, stdout, stderr } = await invoke(tool, args);
        const expected = success ? 0 : args[0] === 'discover' ? 2 : 1;
        assert.equal(exit, expected, 'Unexpected tool result: ' + name + '\n' + stdout + stderr);
        cases.push({ name, exit });
        return stdout;
    }
    const input = path.join(out, 'text.input'), output = path.join(out, 'text.output');
    const text = ';!%&<>\r\n\r\npath=o:\\old\\SYSTEM\nother=O:\\OLDSUFFIX\r\n\xff\0o:\\OLD';
    fs.writeFileSync(input, text, 'latin1');
    await call('literal-text', ['replace-text', input, output, 'O:\\OLD', 'Q:\\LongerRoot'], true);
    const expected = Buffer.from(text.replace(/O:\\OLD/gi, 'Q:\\LongerRoot'), 'latin1');
    assert.deepEqual(fs.readFileSync(output), expected);
    const invalid = path.join(out, 'invalid-output');
    await call('missing-input', ['replace-text', path.join(out, 'missing'), invalid, 'O:\\OLD', 'Q:\\NEW'], false);
    assert(!fs.existsSync(invalid));
    await call('preserve-output', ['replace-text', path.join(out, 'missing'), output, 'O:\\OLD', 'Q:\\NEW'], false);
    assert.deepEqual(fs.readFileSync(output), expected);
    const fixture = path.join(out, 'win31');
    fs.mkdirSync(fixture);
    fs.writeFileSync(path.join(fixture, 'MAIN.GRP'), '');
    const ini = path.join(fixture, 'PROGMAN.INI');
    fs.writeFileSync(ini, '[Groups]\r\nGroup1=O:\\OLD\\MAIN.GRP\r\n');
    assert.match(await call('discover-fixture', ['discover', '31', fixture], true), /^OLD_ROOT=O:\\OLD\r?$/m);
    const discover = ['discover', '31', fixture];
    fs.writeFileSync(ini, ';Group0=O:\\STALE\\MAIN.GRP\r[Groups]\nbroken\nGroup1=O:\\OLD\\MAIN.GRP\r\n');
    assert.match(await call('discover-comments', discover, true), /^OLD_ROOT=O:\\OLD\r?$/m);
    fs.writeFileSync(ini, ' Group1 = "O:\\OLD\\MAIN.GRP" \r\n\0Group3=O:\\OTHER\\MAIN.GRP');
    assert.match(await call('discover-quoted', discover, true), /^OLD_ROOT=O:\\OLD\r?$/m);
    fs.writeFileSync(ini, 'A=O:\\OLD\\MAIN.GRP;note\nB=o:\\old\\MAIN.GRP');
    assert.match(await call('discover-repeat', discover, true), /^OLD_ROOT=O:\\OLD\r?$/m);
    fs.writeFileSync(ini, 'A=O:\\OLD\\MAIN.GRP\nB=O:\\OTHER\\MAIN.GRP');
    await call('discover-conflict', discover, false);
    for (const [cp, name, bytes] of [['932', '\u30bd', '835c'], ['936', '\u6d4b\u8bd5', 'b2e2cad4']]) {
        fs.writeFileSync(path.join(fixture, name + '.GRP'), '');
        fs.writeFileSync(ini, Buffer.concat([Buffer.from('Group=O:\\OLD\\'), Buffer.from(bytes, 'hex'), Buffer.from('.GRP')]));
        assert.match(await call('discover-' + cp, [...discover, '--codepage', cp], true), /^OLD_ROOT=O:\\OLD\r?$/m);
    }
    fs.unlinkSync(ini);
    await call('discover-missing', ['discover', '31', fixture], false);
    console.log('PASS WINPATH literal relocation, discovery and refusal controls');
    return { result: 'pass', cases };
}
