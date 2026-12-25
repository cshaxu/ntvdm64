import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';

const [root, mode, ...extra] = process.argv.slice(2);
assert(root && !extra.length && (mode === undefined || mode === '--negative'),
    'Usage: node verify-nonworker-compiler-closure.mjs <worker Ninja graph> [--negative]');
const source = /\.(?:c|cpp|cxx|asm)$/;
const edges = new Map();
for (const row of fs.readFileSync(path.join(root, 'build.ninja'), 'utf8').split(/\r?\n/)) {
    if (!row.startsWith('build ')) continue;
    const split = row.indexOf(': ');
    if (split < 0) continue;
    const outputs = row.slice(6, split).replaceAll('\\', '/').replaceAll('$:', ':').split(' | ', 1)[0].split(' ');
    const [rule, ...dependencies] = row.slice(split + 2).replaceAll('\\', '/').replaceAll('$:', ':').trim().split(/\s+/);
    const inputs = [];
    let implicit = false;
    for (const item of dependencies) {
        if (item === '||' || item === '|@') break;
        if (item === '|') {
            implicit = true;
            continue;
        }
        if (!implicit || (rule === 'CUSTOM_COMMAND' && /\.(?:obj|lib)$/.test(item))) inputs.push(item);
    }
    const image = outputs.some(output => /\.(?:exe|dll)$/i.test(output));
    for (const output of outputs) {
        edges.set(output, { rule, inputs: image && output.endsWith('.lib') ? [] : inputs });
    }
}

function* closure(root) {
    const seen = new Set();
    const pending = [root];
    while (pending.length) {
        const next = pending.pop();
        if (seen.has(next)) continue;
        seen.add(next);
        yield next;
        pending.push(...(edges.get(next)?.inputs ?? []));
    }
}

assert(edges.get('VDMREDIR.dll')?.inputs.includes('vdmredir-dll-bindings.lib'), 'VDMREDIR omits its bindings');
const providers = [...closure('vdmredir-dll-bindings.lib')].filter(file => source.test(file) && file.includes('/src/compat/'));
assert.deepEqual(providers.map(file => file.split('/src/compat/')[1]).sort(),
    ['redirector/redirector_copy.c', 'redirector/redirector_local.c', 'redirector/redirector_remote.c']);

const dependencies = new Map();
let current;
const records = execFileSync('ninja', ['-C', root, '-t', 'deps'], {
    encoding: 'utf8', windowsHide: true, maxBuffer: 64 * 1024 * 1024
});
for (const row of records.replaceAll('\\', '/').split(/\r?\n/)) {
    if (!row.startsWith(' ')) {
        const match = row.match(/^([^:]+\.obj): #deps \d+.*\(VALID\)/);
        current = match ? [] : undefined;
        if (current) dependencies.set(match[1], current);
    } else if (current) current.push(row.trim());
}

const forbidden = /(?:^|\/)src\/(run16-exe|ntsrv-exe|ntcon-exe|ntmon-exe|ntvdm-exe|ntvwm-exe|wow32-dll|vdmredir-dll|nthook-dll|worker-base)\//;
function verify() {
    let total = 0;
    for (const [target, owner] of [['nthook32.dll', 'nthook-dll'], ['VDMREDIR.dll', 'vdmredir-dll']]) {
        assert(edges.has(target), 'Missing product target: ' + target);
        let count = 0;
        for (const item of closure(target)) {
            if (target === 'VDMREDIR.dll') assert(!['worker-base.lib', 'softpc-bindings.lib',
                'softpc-win32-bindings.lib'].includes(item), 'Private worker archive reached VDMREDIR: ' + item);
            const edge = edges.get(item);
            if (!item.endsWith('.obj') || !edge?.inputs.some(input => source.test(input))) continue;
            const headers = dependencies.get(item);
            if (!headers && (edge.rule.includes('ASM_MASM') || edge.rule === 'asm_x86')) continue;
            assert(headers, 'Missing valid compiler dependencies: ' + target + ': ' + item);
            ++count;
            for (const header of headers) {
                const match = header.match(forbidden);
                assert(!match || match[1] === owner, target + ': ' + item + ': ' + header);
            }
        }
        assert(count, 'No compiler records checked: ' + target);
        total += count;
    }
    return total;
}

if (mode === '--negative') {
    const providers = [...edges].filter(([obj, edge]) => dependencies.has(obj) &&
        edge.inputs.some(input => input.endsWith('/src/nthook-dll/entry.c')));
    assert.equal(providers.length, 1, 'Negative control requires one compiled hook entry');
    dependencies.get(providers[0][0]).push('src/ntvdm-exe/softpc/include/mvdm_shadow_registry.h');
    assert.throws(verify, /mvdm_shadow_registry\.h/);
    console.log('PASS injected private-header negative control');
} else {
    console.log('PASS ' + verify() + ' DLL closure objects, including all archive candidates');
}
