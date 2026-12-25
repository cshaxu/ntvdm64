import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { fixtureOptions } from '../../support/fixture-process.mjs';

export function verifyWowRegistration(root) {
    const read = file => fs.readFileSync(path.join(root, file), 'utf8');
    const header = read('src/compat/xp-abi/wowuserp.h');
    const wow32 = read('src/mvdm-host/wow32/wow32.c');
    const owner = read('src/compat/wow/handlers.c');
    const fields = name => {
        const layout = name === 'IN' ? header.match(/typedef\s+struct\s*\{([^{}]*)\}\s*PFNWOWHANDLERSIN/) :
            header.match(/struct\s+tagAPFNWOWHANDLERSOUT\s*\{([^{}]*)\}/);
        assert(layout, 'Missing WOW registration layout: ' + name);
        return Array.from(layout[1].matchAll(/\b(pfn\w+)\b/g), match => match[1]);
    };
    const assigned = (text, pattern) => Array.from(new Set(Array.from(text.matchAll(pattern), match => match[1]))).sort();
    const input = fields('IN'), output = fields('OUT');
    assert.equal(input.length, 25);
    assert.equal(output.length, 20);
    const accepted = assigned(wow32, /\bpfnIn\.(pfn[A-Za-z0-9_]+)\s*=/g);
    assert.deepEqual(input.filter(name => !accepted.includes(name)), [], 'Missing original input slots');
    const table = owner.match(/PFNWOWHANDLERSOUT\s+table\s*=\s*\{([^{}]*)\{/);
    assert(table && /\*out\s*=\s*table;/.test(owner), 'Missing registered dispatch table');
    const slots = table[1].split(',').map(s => s.trim()).filter(Boolean);
    assert.equal(slots.pop(), '0x05010000');
    assert.equal(slots.length, output.length);
    assert.deepEqual(Object.fromEntries(output.map((field, i) => [field, slots[i]])), {
        pfnGetClassWOWWords: 'compat_wow_user_class_words', pfnDirectedYield: 'compat_wow_give', pfnYieldTask: 'compat_wow_yield',
        pfnInitTask: 'compat_wow_init', pfnWOWCleanup: 'compat_wow_cleanup', pfnRegisterUserHungAppHandlers: 'compat_wow_handlers',
        pfnWowWaitForMsgAndEvent: 'compat_wow_wait_input', pfnGetMenuIndex: 'compat_wow_menu_index',
        pfnRegisterClassWOWA: 'compat_wow_user_register_class', pfnServerLoadCreateCursorIcon: 'compat_wow_picture',
        pfnServerCreateDialog: 'compat_wow_user_create_dialog', pfnFreeDDEData: 'compat_wow_drop', pfnServerLoadCreateMenu: 'compat_wow_menu',
        pfnFillWindow: 'compat_wow_paint', pfnWOWLoadBitmapA: 'compat_wow_bitmap', pfnWOWModuleUnload: 'compat_wow_unload',
        pfnWOWFindWindow: 'compat_wow_user_find_window', pfnWowGetDefWindowProcBits: 'compat_wow_defaults', pfnCsCreateWindowEx: 'compat_wow_create',
        pfnGetFullUserHandle: 'compat_wow_full'
    });
    assert.match(read('src/compat/wow/owner_interface.h'), /^#define FindWindow compat_wow_user_find_window$/m);
    assert.match(owner, /lifecycle->callbacks\s*=\s*\*in;/);
    assert(read('src/mvdm-host/wow32/wuser.c').includes('(pfnOut.pfnWOWModuleUnload)((HANDLE)hModule16)'),
        'Missing guest module unload handoff');
    assert.match(owner, /WINAPI\s+compat_wow_give\([^)]*\)\s*\{[^]*?wow_user_runtime_leave\(t\)[^]*?SwitchToThread\(\)[^]*?compat_wow_user_enter_task\(t\)/);
    assert.match(owner, /WINAPI\s+compat_wow_yield\(void\)\s*\{\s*compat_wow_give\(0\);/);
    assert.match(owner, /WINAPI\s+compat_wow_wait_input\([^)]*\)\s*\{[^]*?compat_wow_user_native_call_begin\([^]*?MsgWaitForMultipleObjectsEx\([^]*?compat_wow_user_native_call_end\(/);
    assert.doesNotMatch(owner, /\bxxx(?:DirectedYield|UserYield|SleepTask)\s*\(/);
    return { result: 'WOW32_REGISTRATION_SURFACE_OK', evidenceKind: 'ABI slot assignment audit',
        inputSlots: input.length, outputSlots: output.length, unboundUnusedOutputSlots: [], pinnedBuildInfo: '05010000' };
}

if (process.argv[1] && path.resolve(process.argv[1]).toLowerCase() === fileURLToPath(import.meta.url).toLowerCase()) {
    const { RepositoryRoot } = fixtureOptions(['RepositoryRoot']);
    console.log(JSON.stringify(verifyWowRegistration(RepositoryRoot), null, 2));
}
