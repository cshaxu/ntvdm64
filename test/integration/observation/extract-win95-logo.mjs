// Identity-bound historical Win95 fixture; production decoding belongs to WINLOGO.
import assert from 'node:assert/strict';
import { execFileSync } from '../../support/integration-process.mjs';
import { createHash } from 'node:crypto';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, repo } from '../../support/fixture-process.mjs';
const { IoSys, Output } = fixtureOptions(['IoSys', 'Output']);
const sha = bytes => createHash('sha256').update(bytes).digest('hex');
const identity = sha(fs.readFileSync(IoSys));
assert.equal(identity, '325695a4b4022a6fb373263d41e51f8ca0947f449dba61741eafaabc8ad34673',
    'Unsupported historical Win95 IO.SYS fixture');
execFileSync(path.join(repo, 'assets/release/addon.tools/winlogo.EXE'), [IoSys, Output], {timeout:10000});
const bitmap = fs.readFileSync(Output);
assert.equal(sha(bitmap), 'd955e60ed9bff8056dc3829832de7ab35ccd33752db4481287b4b1ca9524c62f');
console.log(JSON.stringify({inputSha256:identity, outputSha256:sha(bitmap), bytes:bitmap.length, width:320, height:400}));
