import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, repo, runOwned, writeJson } from '../../../support/fixture-process.mjs';

const { OutputRoot, Tool } = fixtureOptions(['OutputRoot', 'Tool']);
const out = freshEvidence('OutputRoot', ['--output-root', path.resolve(repo, OutputRoot)]);
const tool = fs.realpathSync(Tool);
const cases = [];
async function call(name, args, success) {
    const log = path.join(out, name + '.log');
    const result = await runOwned(tool, args, { stdout: log, timeout: 30000 });
    assert.equal(result.exit === 0, success, 'Unexpected tool result: ' + log);
    cases.push({ name, exit: result.exit });
    return fs.readFileSync(log, 'utf8');
}
const input = path.join(out, 'text.input'), output = path.join(out, 'text.output');
const text = ';!%&<>\r\n\r\npath=o:\\old\\SYSTEM\nother=O:\\OLDSUFFIX\r\n\xff\0o:\\OLD';
fs.writeFileSync(input, text, 'latin1');
await call('literal-text', ['replace-text', input, output, 'O:\\OLD', 'Q:\\LongerRoot'], true);
assert(fs.readFileSync(output).equals(Buffer.from(text.replace(/O:\\OLD/gi, 'Q:\\LongerRoot'), 'latin1')));
const invalid = path.join(out, 'invalid-output');
await call('missing-input', ['replace-text', path.join(out, 'missing'), invalid, 'O:\\OLD', 'Q:\\NEW'], false);
assert(!fs.existsSync(invalid));
const fixture = path.join(out, 'win31');
fs.mkdirSync(fixture);
fs.writeFileSync(path.join(fixture, 'MAIN.GRP'), '');
const ini = path.join(fixture, 'PROGMAN.INI');
fs.writeFileSync(ini, '[Groups]\r\nGroup1=O:\\OLD\\MAIN.GRP\r\n');
assert.match(await call('discover-fixture', ['discover', '31', fixture], true), /^OLD_ROOT=O:\\OLD\r?$/m);
fs.unlinkSync(ini);
await call('discover-missing', ['discover', '31', fixture], false);
writeJson(path.join(out, 'result.json'), { result: 'pass', cases });
console.log('PASS WINPATH literal relocation, discovery and refusal controls');
