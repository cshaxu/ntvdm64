import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildFixture, freshEvidence, hashFile, repo, runOwned } from './fixture-process.mjs';

const out = freshEvidence('BuildRoot');
const fixture = 'mouse-callback-reentry';
const cache = path.join(repo, 'build/.ninja/fixtures-x86');
const built = await buildFixture(['x86', fixture], { stdout: path.join(out, 'build.log') });
assert.equal(built.exit, 0, 'Mouse callback fixture build failed');
const report = path.join(out, 'result.txt');
const result = await runOwned(path.join(cache, fixture + '.exe'), [], { stdout: report });
assert.equal(result.exit, 0, 'Mouse callback frame regression');
const inputs = [
    'src/mvdm-host/softpc.new/host/src/nt_mouse.c',
    'test/observation/fixtures/mouse_consume_reentry.c',
    'build/.ninja/fixtures-x86/mouse-consume.inc',
    'src/mvdm-host/softpc.new/base/keymouse/mouse_io.c',
    'test/observation/fixtures/mouse_callback_reentry.c',
    'build/.ninja/fixtures-x86/mouse-callback-return.inc',
    'build/.ninja/fixtures-x86/mouse-callback-enter.inc'
];
const rows = ['"Algorithm","Hash","Path"'];
for (const relative of inputs) {
    const file = path.join(repo, relative);
    rows.push(['SHA256', hashFile(file), file].map(value => '"' + value.replaceAll('"', '""') + '"').join(','));
}
fs.writeFileSync(path.join(out, 'inputs.csv'), rows.join('\r\n') + '\r\n');
process.stdout.write(fs.readFileSync(report));
