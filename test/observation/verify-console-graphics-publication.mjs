import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildFixture, fixtureOptions, freshEvidence, repo, runOwned } from './fixture-process.mjs';

const { BuildRoot, Architecture = 'x86' } = fixtureOptions(['BuildRoot'], ['Architecture']);
const arch = Architecture.toLowerCase();
assert(['x86', 'x64'].includes(arch), 'Expected x86 or x64');
const root = freshEvidence('BuildRoot', ['--build-root', BuildRoot]);
const fixture = 'console-graphics-publication';
const built = await buildFixture([arch, fixture], { stdout: path.join(root, 'build.log') });
assert.equal(built.exit, 0, 'Graphics publication fixture build failed');
const output = path.join(root, 'results.txt');
const result = await runOwned(path.join(repo, 'build/.ninja', 'fixtures-' + arch, fixture + '.exe'), [], { stdout: output });
assert.equal(result.exit, 0, 'Graphics publication fixture failed');
process.stdout.write(fs.readFileSync(output));
