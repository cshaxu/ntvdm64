import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { fixtureOptions } from '../../support/fixture-process.mjs';

export function verifyWowRegistration(root) {
    const read = file => fs.readFileSync(path.join(root, file), 'utf8');
    const header = read('src/non-mvdm/public/internal/windows/inc/wowuserp.h');
    const wow32 = read('src/mvdm-host/wow32/wow32.c');
    const owner = read('src/non-mvdm/windows/core/ntuser/client/clglobal.c');
    const registration = owner + '\n' + read('src/compat/wow_user_registration_state.c');
    const fields = name => {
        const layout = header.match(new RegExp('typedef\\s+struct\\s+tagAPFNWOWHANDLERS' + name + '\\s*\\{([\\s\\S]*?)\\}\\s*PFNWOWHANDLERS'));
        assert(layout, 'Missing WOW registration layout: ' + name);
        return Array.from(layout[1].matchAll(/\b(pfn[A-Za-z0-9_]+)\s*;/g), match => match[1]);
    };
    const assigned = (text, pattern) => Array.from(new Set(Array.from(text.matchAll(pattern), match => match[1]))).sort();
    const input = fields('IN'), output = fields('OUT');
    assert.equal(input.length, 25);
    assert.equal(output.length, 20);
    const accepted = assigned(wow32, /\bpfnIn\.(pfn[A-Za-z0-9_]+)\s*=/g);
    assert.deepEqual(input.filter(name => !accepted.includes(name)), [], 'Missing original input slots');
    assert.deepEqual(assigned(owner, /\boutput->(pfn[A-Za-z0-9_]+)\s*=/g), output.sort(), 'Output assignments differ');
    for (const marker of [
        'output->pfnWOWModuleUnload = registered_module_unload;',
        'output->dwBldInfo = WOW_USER_BUILD_INFO;',
        'output->pfnGetFullUserHandle = registered_full_handle;',
        'output->pfnWOWLoadBitmapA = wow_bitmap_load;'
    ]) assert(owner.includes(marker), 'Missing registration: ' + marker);
    assert(registration.includes('wow_input_handlers = *input;'), 'Missing retained WOW inputs');
    assert(read('src/mvdm-host/wow32/wuser.c').includes('(pfnOut.pfnWOWModuleUnload)((HANDLE)hModule16)'),
        'Missing guest module unload handoff');
    for (const [name, call] of [
        ['registered_directed_yield', 'wow_user_task_lifecycle_directed_yield'],
        ['registered_yield_task', 'wow_user_task_lifecycle_yield'],
        ['registered_wait_for_message', 'wow_user_task_lifecycle_wait']
    ]) {
        const body = registration.match(new RegExp('\\bWINAPI\\s+' + name + '\\([^)]*\\)\\s*\\{([\\s\\S]*?)\\r?\\n\\}'));
        assert(body?.[1].includes(call + '('), 'Scheduler does not call the USER lock owner: ' + name);
        assert.doesNotMatch(body[1], /\bxxx(?:DirectedYield|UserYield|SleepTask)\s*\(/);
    }
    return { result: 'WOW32_REGISTRATION_SURFACE_OK', evidenceKind: 'ABI slot assignment audit',
        inputSlots: input.length, outputSlots: output.length, unboundUnusedOutputSlots: [], pinnedBuildInfo: '05010000' };
}

if (process.argv[1] && path.resolve(process.argv[1]).toLowerCase() === fileURLToPath(import.meta.url).toLowerCase()) {
    const { RepositoryRoot } = fixtureOptions(['RepositoryRoot']);
    console.log(JSON.stringify(verifyWowRegistration(RepositoryRoot), null, 2));
}
