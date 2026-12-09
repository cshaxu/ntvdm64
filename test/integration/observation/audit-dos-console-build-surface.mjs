import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';
import { parseArgs } from 'node:util';
import { repo } from '../../support/fixture-process.mjs';

const { values } = parseArgs({ options: {
    'repository-root': { type: 'string', default: repo },
    'ninja-graph': { type: 'string', default: 'build/.ninja/msvc-x86-release/worker/build.ninja' },
    callsites: { type: 'boolean' }, dumpbin: { type: 'string' }, 'verify-frontend-boundary': { type: 'boolean' }
} });
const root = fs.realpathSync(values['repository-root']);
const graph = fs.realpathSync(path.resolve(root, values['ninja-graph']));
const boundary = values['verify-frontend-boundary'];
const tool = values.dumpbin && fs.realpathSync(values.dumpbin);
assert(!boundary || tool, 'Frontend boundary verification requires Dumpbin');
const graphDir = path.dirname(graph);
const capture = (file, args) => execFileSync(file, args,
    { cwd: graphDir, windowsHide: true, encoding: 'utf8', maxBuffer: 64 * 1024 * 1024, timeout: 45000 });
const objects = [];
const sources = new Map();
for (const entry of JSON.parse(capture('ninja.exe', ['-f', path.basename(graph), '-t', 'compdb']))) {
    if (!/\.c$/i.test(entry.file) || !/\.obj$/i.test(entry.output)) continue;
    const source = path.resolve(entry.directory, entry.file);
    const relative = path.relative(root, source).replaceAll('\\', '/');
    if (!/^src\/(mvdm-host|ntvdm-exe)\//i.test(relative)) continue;
    assert(fs.statSync(source).isFile(), 'Missing selected source: ' + source);
    const object = path.resolve(entry.directory, entry.output);
    sources.set(relative.toLowerCase(), { relative, source });
    objects.push({ relative, mirror: /^src\/mvdm-host\//i.test(relative), object });
}
assert(sources.size, 'No selected worker C translation units');
const candidates = [];
const ignored = /\/\*[\s\S]*?\*\/|\/\/[^\r\n]*|"(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*'/g;
for (const { relative, source } of [...sources.values()].sort((a, b) => a.relative.localeCompare(b.relative))) {
    const text = fs.readFileSync(source, 'utf8');
    if (!text.includes('Console')) continue;
    const code = text.replace(ignored, match => match.replace(/[^\r\n]/g, ' '));
    for (const [index, line] of code.split(/\r?\n/).entries()) {
        for (const match of line.matchAll(/\b([A-Za-z_][A-Za-z_0-9]*Console[A-Za-z_0-9]*)\s*\(/g))
            candidates.push({ relative, line: index + 1, api: match[1] });
    }
}
assert(candidates.length, 'No Console boundary candidates found');
const counts = new Map();
for (const { api } of candidates) counts.set(api, (counts.get(api) ?? 0) + 1);
console.log('Selected worker C units: ' + sources.size);
console.log('Lexical Console occurrences: ' + candidates.length);
console.log('Files with occurrences: ' + new Set(candidates.map(item => item.relative)).size);
console.log('Distinct spellings: ' + counts.size);
if (values.callsites) {
    for (const { relative, line, api } of candidates) console.log(relative + ':' + line + ': ' + api);
} else {
    for (const [api, count] of [...counts].sort(([a], [b]) => a.localeCompare(b))) console.log(api + ': ' + count);
}
console.log('AUDIT ONLY: includes declarations, definitions and inactive branches');

if (tool) {
    console.log('Compiled Console function references:');
    const bypasses = [];
    let mirrorObjects = 0;
    for (let offset = 0; offset < objects.length; offset += 24) {
        const batch = objects.slice(offset, offset + 24);
        for (const { object } of batch) assert(fs.statSync(object).isFile(), 'Missing compiled object: ' + object);
        const report = capture(tool, ['/nologo', '/symbols', ...batch.map(({ object }) => object)]);
        const headings = [...report.matchAll(/^Dump of file (.+?)\r?$/gmi)];
        assert.equal(headings.length, batch.length, 'Incomplete Dumpbin object report');
        for (const [index, item] of batch.entries()) {
            assert.equal(path.resolve(graphDir, headings[index][1]).toLowerCase(), item.object.toLowerCase(), 'Dumpbin object order changed');
            if (item.mirror) ++mirrorObjects;
            const begin = headings[index].index;
            const end = headings[index + 1]?.index ?? report.length;
            for (const line of report.slice(begin, end).split(/\r?\n/)) {
                const decorated = line.match(/UNDEF.*External\s+\|\s+__imp__(\w+)@\d+/i)?.[1];
                if (boundary && item.mirror && decorated && /Console|^(GetCursorPos|SetCursorPos|GetClipCursor|ClipCursor)$/i.test(decorated)) {
                    const control = /^SetConsoleCtrlHandler$/i.test(decorated) && /\/softpc[.]new\/host\/src\/nt_event[.]c$/i.test(item.relative);
                    if (!control) bypasses.push(item.relative + ': ' + decorated);
                }
                const direct = line.match(/UNDEF.*\(\).*External\s+\|\s+(\S*Console\S*)/i)?.[1];
                const imported = /Console/i.test(decorated ?? '') && line.match(/\|\s+(__imp__\w+@\d+)/i)?.[1];
                if (direct || imported) console.log(item.relative + ': ' + (direct || imported));
            }
        }
    }
    if (boundary) {
        assert(mirrorObjects > 0, 'No compiled mirror objects checked');
        assert.deepEqual(bypasses, [], 'Direct mirror frontend bypasses');
        console.log('PASS compiled frontend boundary: ' + mirrorObjects + ' mirror objects; nt_event control registration exempt');
    }
}
