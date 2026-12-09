import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { cmdLine, freshEvidence, hashFile, repo, runOwned, writeJson } from '../../support/fixture-process.mjs';

const root = freshEvidence('BuildRoot');
const tool = path.join(repo, 'build/.ninja/build-tools/prepare-test-inputs.cmd');
const input = path.join(root, 'input.bin'), output = path.join(root, 'out');
const renamed = path.join(output, 'renamed.bin');
fs.writeFileSync(input, Buffer.from([0, 13, 10, 255, 128, 65]));
const original = hashFile(input);
const cases = [
    ['copy', output, input, 'renamed.bin'],
    ['duplicate', output, input, 'renamed.bin'],
    ['escape', output, input, '../escaped.bin'],
    ['missing', output, path.join(root, 'absent.bin'), 'missing.bin'],
    ['directory', output, output, 'directory.bin'],
    ['outside', repo, input, 'unowned.bin']
];
const results = [];
for (const [name, target, source, leaf] of cases) {
    const command = cmdLine(tool, [target, source, leaf]);
    const result = await runOwned(process.env.ComSpec || 'cmd.exe', ['/d', '/v:off', '/s', '/c', command], {
        windowsVerbatimArguments: true, timeout: 30000,
        stdout: path.join(root, name + '.stdout.txt'), stderr: path.join(root, name + '.stderr.txt')
    });
    results.push({ name, command, ...result });
    assert.equal(result.exit === 0, name === 'copy', 'Unexpected input preparation result: ' + name);
    assert.equal(hashFile(input), original, 'Source changed');
    assert.equal(hashFile(renamed), original, 'Output changed');
}
assert(!fs.existsSync(path.join(root, 'escaped.bin')), 'Traversal produced output');
writeJson(path.join(root, 'result.json'), { results, sha256: original });
console.log('PASS binary rename, no overwrite, no traversal, missing/directory/outside output rejected');
