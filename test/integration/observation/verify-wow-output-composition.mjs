import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';
import { parseArgs } from 'node:util';
import { hashFile, repo } from '../../support/fixture-process.mjs';
import { verifyWowRegistration } from './verify-wow32-registration-surface.mjs';

const { values } = parseArgs({ options: {
    'build-root': { type: 'string', default: 'build/.ninja/msvc-x86-release/wow32' },
    'xp-root': { type: 'string', default: 'O:/repos.external/winxpscodes' },
    'require-local-registration': { type: 'boolean' }
} });
const build = fs.realpathSync(path.resolve(repo, values['build-root']));
const relative = path.relative(fs.realpathSync(path.join(repo, 'build')), build);
assert(relative && !path.isAbsolute(relative) && relative.split(path.sep)[0] !== '..', 'Select a repository build root');

const revision = 'a2f6d7c93aa4f11efc51147566d5961c59a8ef89';
const source = 'Source/XPSP1/NT/windows/core/ntuser/client/client.c';
const read = file => fs.readFileSync(file, 'utf8');
const original = execFileSync('git', ['-C', values['xp-root'], 'cat-file', 'blob', revision + ':' + source],
    { encoding: 'utf8', windowsHide: true, timeout: 30000 });
const start = original.indexOf('ULONG_PTR UserRegisterWowHandlers(');
const end = original.indexOf('return (ULONG_PTR)&gSharedInfo;', start);
assert(start >= 0 && end > start, 'XP registration boundaries missing');
const assignments = [...original.slice(start, end).matchAll(/apfnWowOut->(pfn\w+)\s*=\s*(\w+)\s*;/g)];
const header = read(path.join(repo, 'src/non-mvdm/public/internal/windows/inc/wowuserp.h'));
const layout = header.match(/\bpfnCsCreateWindowEx;[\s\S]*?\bpfnFillWindow;/);
assert(layout, 'Output ABI boundaries missing');
const fields = Array.from(layout[0].matchAll(/\b(pfn\w+)\s*;/g), match => match[1]).sort();
assert.equal(fields.length, 20);
assert.deepEqual(assignments.map(match => match[1]).sort(), fields, 'XP output ABI slots differ');

const bridge = path.join(repo, 'src/compat/wow_user_registration_bridge.c');
const owner = path.join(repo, 'src/non-mvdm/windows/core/ntuser/client/clglobal.c');
assert(read(bridge).includes('provider->exchange(input, output);'), 'Missing provider exchange');
const exchange = read(owner).match(/^void WINAPI wow_original_registration_exchange\([\s\S]*?^}/m);
assert(exchange, 'Missing registration exchange');
const local = [...exchange[0].matchAll(/output->(pfn\w+)\s*=\s*([^;]+);/g)];
assert.deepEqual(local.map(match => match[1]).sort(), fields, 'Local output ABI slots differ');
assert(local.every(match => match[2].trim()), 'Empty output assignment');
const surface = verifyWowRegistration(repo);

const mapPath = path.join(build, 'wow32.dll.map'), map = read(mapPath);
const bindings = {
    pfnServerLoadCreateCursorIcon: 'wow_private_user_load_create_cursor_icon',
    pfnServerLoadCreateMenu: 'wow_private_user_load_create_menu',
    pfnGetMenuIndex: 'wow_private_user_get_menu_index',
    pfnWowGetDefWindowProcBits: 'wow_private_user_get_def_window_proc_bits',
    pfnFillWindow: 'registered_fill_window'
};
const cores = {
    pfnWowGetDefWindowProcBits: 'WowGetDefWindowProcBits', pfnDirectedYield: 'xxxDirectedYield',
    pfnYieldTask: 'xxxUserYield', pfnWowWaitForMsgAndEvent: 'xxxSleepTask',
    pfnRegisterClassWOWA: 'wow_original_register_class',
    pfnRegisterUserHungAppHandlers: 'xxxRegisterUserHungAppHandlers', pfnInitTask: 'xxxInitTask'
};
const symbol = name => name
    ? map.match(new RegExp('^\\s*\\d+:\\w+\\s+_' + name + '@\\d+\\s+[^\\r\\n]+\\r?$', 'm'))?.[0].trim() ?? null
    : null;
assert(symbol('W32Init'), 'Missing selected WOW32 ABI symbols');
const registration = symbol('UserRegisterWowHandlers');
const registrationKind = !registration ? 'absent' : /:[^\s]+\.dll\s*$/i.test(registration)
    ? 'external-dll-import' : 'local-symbol-runtime-unverified';
const localRegistrationGate = registrationKind === 'local-symbol-runtime-unverified';
const slots = assignments.map(([, slot, originalOwner]) => ({
    slot, originalOwner, originalSymbol: symbol(originalOwner),
    bindingCandidate: bindings[slot] ?? null, bindingSymbol: symbol(bindings[slot]),
    recoveredCore: cores[slot] ?? null, recoveredCoreSymbol: symbol(cores[slot]),
    acceptance: 'not-established-by-symbol-presence'
}));
console.log(JSON.stringify({
    kind: 'composition-observation-not-runtime-acceptance',
    originalRegistrationRevision: revision, originalRegistrationSource: source,
    localExchangeSHA256: hashFile(owner), registrationSurface: surface.result,
    localRegistrationBridgeSHA256: hashFile(bridge),
    providerSHA256: hashFile(path.join(build, 'wow32.dll')), mapSHA256: hashFile(mapPath),
    registrationSymbol: registration, registrationKind, localRegistrationGate, localOutputSlotCount: local.length, slots
}, null, 2));
if (values['require-local-registration']) assert(localRegistrationGate, 'WOW output registration is ' + registrationKind);
