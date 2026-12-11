import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const repo = fileURLToPath(new URL('../../../../', import.meta.url));
function walk(directory) {
    return fs.readdirSync(directory, { withFileTypes: true }).flatMap(entry => {
        const file = path.join(directory, entry.name);
        return entry.isDirectory() ? walk(file) : [file];
    });
}
let commands = 0;
let templates = 0;
for (const file of walk(path.join(repo, 'tools'))) {
    if (!/\.cmd(?:\.in)?$/i.test(file)) continue;
    const source = fs.readFileSync(file, 'utf8');
    assert(!/\b(?:node(?:\.exe)?|powershell(?:\.exe)?|pwsh(?:\.exe)?|python(?:\.exe)?)\b|\.mjs\b/i.test(source), file);
    if (/\\(?:win[^\\]*-setup|common)\\/i.test(file)) {
        assert(!/\bcmake(?:\.exe)?\b/i.test(source), file);
    }
    if (/\.in$/i.test(file)) templates++;
    else commands++;
}
for (const file of walk(path.join(repo, 'tools/build'))) {
    if (!/(?:\.cmake|CMakeLists\.txt)$/i.test(file)) continue;
    assert(!/NTVDM_NODE|\bnode\.exe\b|\.mjs\b/.test(fs.readFileSync(file, 'utf8')), file);
}
console.log(`PASS ${commands} CMDs and ${templates} templates; patch packages have no interpreter/CMake dependency; build CMake has no Node dependency`);
