import assert from 'node:assert/strict';
import { execFileSync } from '../../support/integration-process.mjs';
import fs from 'node:fs';
import path from 'node:path';
import { parseArgs } from 'node:util';
import { hashFile, repo } from '../../support/fixture-process.mjs';
import { verifyWowRegistration } from '../../support/verify-wow32-registration-surface.mjs';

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
    { encoding: 'utf8', timeout: 30000 });
const start = original.indexOf('ULONG_PTR UserRegisterWowHandlers(');
const end = original.indexOf('return (ULONG_PTR)&gSharedInfo;', start);
assert(start >= 0 && end > start, 'XP registration boundaries missing');
const assignments = [...original.slice(start, end).matchAll(/apfnWowOut->(pfn\w+)\s*=\s*(\w+)\s*;/g)];
const header = read(path.join(repo, 'src/compat/xp-abi/wowuserp.h'));
const layout = header.match(/struct\s+tagAPFNWOWHANDLERSOUT\s*\{([^{}]*)\}/);
assert(layout, 'Output ABI boundaries missing');
const fields = Array.from(layout[1].matchAll(/\b(pfn\w+)\b/g), match => match[1]);
assert.equal(fields.length, 20);
assert.deepEqual(assignments.map(match => match[1]).sort(), [...fields].sort(), 'XP output ABI slots differ');

const owner = path.join(repo, 'src/compat/wow/handlers.c');
const exchange = read(owner).match(/PFNWOWHANDLERSOUT\s+table\s*=\s*\{([^{}]*)\{/);
assert(exchange, 'Missing registration exchange');
const local = exchange[1].split(',').map(s => s.trim()).filter(Boolean);
assert.equal(local.pop(), '0x05010000');
assert.equal(local.length, fields.length);
const bindings = Object.fromEntries(fields.map((field, i) => [field, local[i]]));
const surface = verifyWowRegistration(repo);
const mapPath = path.join(build, 'wow32.dll.map'), map = read(mapPath);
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
    acceptance: 'not-established-by-symbol-presence'
}));
console.log(JSON.stringify({
    kind: 'composition-observation-not-runtime-acceptance',
    originalRegistrationRevision: revision, originalRegistrationSource: source,
    localExchangeSHA256: hashFile(owner), registrationSurface: surface.result,
    providerSHA256: hashFile(path.join(build, 'wow32.dll')), mapSHA256: hashFile(mapPath),
    registrationSymbol: registration, registrationKind, localRegistrationGate, localOutputSlotCount: local.length, slots
}, null, 2));
if (values['require-local-registration']) assert(localRegistrationGate, 'WOW output registration is ' + registrationKind);
