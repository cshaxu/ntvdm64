import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const root = process.argv[2] ?? fileURLToPath(new URL('../../../../build/.ninja/', import.meta.url));
const write = 'lib_win32_process_hook_payload_write';
const take = 'lib_win32_process_hook_payload_take';
const attach = 'lib_win32_process_hook_startup_attach';
const products = {
    'msvc-x86-release/worker/nthook32.dll.map': [write, take, attach],
    'msvc-x64-release/hook/nthook64.dll.map': [write, take, attach],
    'msvc-x86-release/worker/ntvdm.exe.map': [write],
    'msvc-x64-release/worker/ntvwm.exe.map': [write],
    'msvc-x64-release/launcher/run16.exe.map': [take]
};

function check(text, required) {
    assert.doesNotMatch(text, /detour/i, 'Detours-linked symbol or object');
    const missing = required.filter(name => !text.includes(name));
    assert.equal(missing.length, 0, 'Missing product symbols: ' + missing.join(', '));
}

for (const [file, required] of Object.entries(products)) {
    const text = fs.readFileSync(path.join(root, file), 'utf8');
    check(text, required);
    assert.throws(() => check(text + '\nDetourTransactionBegin\n', required), /Detours-linked/);
    console.log('PASS ' + file);
}
console.log('PASS product link maps use the expected payload providers and reject Detours');
