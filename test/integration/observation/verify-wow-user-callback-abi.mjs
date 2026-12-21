import assert from 'node:assert/strict';
import { spawnSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, hashFile, repo } from '../../support/fixture-process.mjs';

const { RepositoryRoot, BuildRoot, Dumpbin } = fixtureOptions(['BuildRoot'], ['RepositoryRoot', 'Dumpbin']);
const root = fs.realpathSync(RepositoryRoot ?? repo);
const build = fs.realpathSync(BuildRoot);
const dumpbin = Dumpbin ?? (() => {
    const cache = fs.readFileSync(path.join(build, 'CMakeCache.txt'), 'utf8');
    const compiler = /^CMAKE_C_COMPILER:[^=]+=(.+)\r?$/m.exec(cache)?.[1].trim();
    assert(compiler, 'CMake cache does not select the product compiler');
    return path.join(path.dirname(compiler), 'dumpbin.exe');
})();
const bytes = {
    pfnLocalAlloc: 12, pfnLocalReAlloc: 20, pfnLocalLock: 8, pfnLocalUnlock: 8, pfnLocalSize: 8,
    pfnLocalFree: 8, pfnGetExpWinVer: 4, pfn16GlobalAlloc: 8, pfn16GlobalFree: 4, pfnEmptyCB: 0,
    pfnFindResourceEx: 16, pfnLoadResource: 8, pfnFreeResource: 8, pfnLockResource: 8,
    pfnUnlockResource: 8, pfnSizeofResource: 8, pfnWowWndProcEx: 24, pfnWowDlgProcEx: 24,
    pfnWowEditNextWord: 20, pfnWowCBStoreHandle: 8, pfnGetProcModule16: 4, pfnWowMsgBoxIndirectCallback: 8,
    pfnWowIlstrsmp: 8, pfnWOWTellWOWThehDlg: 4, pfnWowTask16SchedNotify: 8
};
const source = path.join(root, 'src/mvdm-host/wow32/wow32.c');
const header = path.join(root, 'src/compat/private/wowuserp.h');
const code = fs.readFileSync(source, 'utf8');
const declarations = fs.readFileSync(header, 'utf8');
const table = /typedef\s+struct\s*\{([^{}]*)\}\s*PFNWOWHANDLERSIN/.exec(declarations);
assert(table, 'Missing original input table');
const fields = [...table[1].matchAll(/([^;\n]+?)\s*\b(pfn\w+)\b[^;]*;/g)];
assert.equal(fields.length, Object.keys(bytes).length, 'Callback inventory changed');
assert.equal(new Set(fields.map(field => field[2])).size, fields.length, 'Duplicate original table field');
const assigned = new Map();
const casts = { pfnWowWndProcEx: '(PFNWOWWNDPROCEX)W32Win16WndProcEx', pfnWowDlgProcEx: '(PFNWOWDLGPROCEX)W32Win16DlgProcEx' };
for (const [, slot, expression] of code.matchAll(/pfnIn\.(\w+)\s*=\s*([^;]+);/g)) {
    let target = expression.trim();
    if (target === casts[slot]) target = target.slice(target.indexOf(')') + 1);
    assert(Object.hasOwn(bytes, slot) && !assigned.has(slot) && /^\w+$/.test(target),
        'Unknown, duplicate or cast callback assignment: ' + slot);
    assigned.set(slot, target);
}
assert.equal(assigned.size, fields.length, 'Missing input callback assignment');

const names = ['wow32', 'wcall32', 'wcall16', 'wcommdlg', 'win95', 'wres32', 'wuclip', 'wmdisp32', 'wudlg',
    'wumsg', 'wuwind', 'wgfont', 'wuser', 'wdde'];
const symbols = new Map();
const objects = [];
for (const name of names) {
    const target = 'original_' + name;
    const directory = path.join(build, 'CMakeFiles', target + '.dir');
    const candidates = fs.readdirSync(directory, { recursive: true, withFileTypes: true })
        .filter(entry => entry.isFile() && entry.name.toLowerCase() === name + '.c.obj');
    assert.equal(candidates.length, 1, 'Expected one CMake object for ' + target);
    const image = path.join(candidates[0].parentPath, candidates[0].name);
    const result = spawnSync(dumpbin, ['/symbols', image], { windowsHide: true, encoding: 'utf8', timeout: 15000 });
    if (result.error) throw result.error;
    assert.equal(result.status, 0, 'Unable to inspect ' + image);
    const defined = new Set();
    const undefinedSymbols = new Set();
    for (const [, section, symbol] of result.stdout.matchAll(/^\s*[0-9a-f]+\s+[0-9a-f]+\s+(UNDEF|SECT\w+).*\|\s*(\S+)(?:[ \t]+.*)?$/gim)) {
        (section.toUpperCase() === 'UNDEF' ? undefinedSymbols : defined).add(symbol);
    }
    assert(defined.size, 'Missing COFF symbol table: ' + image);
    symbols.set(name, { defined, undefined: undefinedSymbols });
    objects.push({ path: path.relative(build, image), sha256: hashFile(image) });
}
const has = (object, kind, symbol) => symbols.get(object)[kind].has(symbol);
const callbacks = fields.map(([, type, slot]) => {
    const convention = slot === 'pfnWowTask16SchedNotify' ? 'unbound' : 'WINAPI';
    if (convention === 'WINAPI') {
        if (type.includes('*')) assert.match(type, /\(WINAPI\s*\*/, 'Wrong convention for ' + slot);
        else assert(declarations.includes('(WINAPI *' + type.trim() + ')'), 'Wrong convention for ' + slot);
    }
    const argumentBytes = bytes[slot];
    const binding = assigned.get(slot);
    if (slot === 'pfnWowTask16SchedNotify') {
        assert.equal(binding, 'NULL', 'Scheduling slot must be explicitly unbound');
        return { slot, type, convention, argumentBytes, symbol: null };
    }
    const symbol = '_' + binding + '@' + argumentBytes;
    assert(has('wow32', 'undefined', symbol), 'Formal caller does not reference ' + symbol);
    const owners = names.filter(name => has(name, 'defined', symbol));
    assert.equal(owners.length, 1, 'Expected one definition of ' + symbol);
    return { slot, type, convention, argumentBytes, symbol, object: owners[0] };
});
for (const object of ['wudlg', 'wuwind']) {
    assert(has(object, 'undefined', '_W32Win16DlgProcEx@24'), 'Dialog consumer ABI mismatch: ' + object);
}
const nativeCallbacks = { 'W32EnumFontFunc@16': 'wgfont', 'W32GrayStringProc@12': 'wuser',
    'W32EnumWindowFunc@8': 'wuwind', 'W32DDEFreeGlobalMem32@4': 'wdde' };
for (const [name, owner] of Object.entries(nativeCallbacks)) assert(has(owner, 'defined', '_' + name), 'Wrong native callback ABI: ' + name);
assert.match(code, /RegisterWowBaseHandlers\(W32DDEFreeGlobalMem32\)/, 'Global-free hook lost its original owner');
assert(has('wumsg', 'undefined', '__imp__CallMsgFilterA@8'), 'Missing native ANSI CallMsgFilter import');
console.log(JSON.stringify({ marker: 'WOW_USER_INPUT_CALLBACK_ABI_XP25_OK', sourceSha256: hashFile(source),
    headerSha256: hashFile(header), callbacks, nativeCallbacks, objects,
    dialogCallback: 'Both dialog and window thunks reference the registrar callback definition',
    nativeMessageFilters: 'XP ANSI caller directly imports USER32 CallMsgFilterA',
    limitation: 'Static x86 input-table ABI inspection' }, null, 2));
