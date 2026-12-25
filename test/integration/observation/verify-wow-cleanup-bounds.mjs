import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, repo } from '../../support/fixture-process.mjs';
import { runSelectedFixtures } from './verify-wow-selected-fixtures.mjs';

const { RepositoryRoot = repo, XpRoot = 'O:/repos.external/winxpscodes', BuildRoot } =
    fixtureOptions([], ['RepositoryRoot', 'XpRoot', 'BuildRoot']);
const revision = 'a2f6d7c93aa4f11efc51147566d5961c59a8ef89:Source/XPSP1/NT/windows/core/ntuser/';
const original = file => execFileSync('git.exe', ['-C', XpRoot, 'cat-file', 'blob', revision + file],
    { encoding: 'utf8', windowsHide: true, timeout: 30000 });
const read = file => fs.readFileSync(path.join(RepositoryRoot, file), 'utf8');
const xp = original('kernel/cleanup.c');
const owner = read('src/compat/wow/wow_window.c');
for (const contract of ['for (iSel = ICLS_BUTTON; iSel < ICLS_MAX; iSel++)', 'if (iSel == ICLS_MAX)'])
    assert(xp.includes(contract), 'XP class lookup bound changed: ' + contract);
// The new owner has no ICLS-indexed restoration arrays. A class stays in the
// bounded module list until USER confirms it has no remaining live windows.
const cleanup = owner.match(/VOID WINAPI compat_wow_user_class_cleanup\([\s\S]*?^}/m)?.[0];
assert(cleanup && cleanup.includes('compat_wow_class **p=&compat_wow_classes;'));
assert.match(cleanup, /if\(c->module==module&&UnregisterClassA\(MAKEINTATOM\(c->atom\),module\)\)\{\*p=c->next;free\(c\);\}\s*else p=&c->next;/);
assert.doesNotMatch(owner, /ICLS_MAX|atomSysClass\[|restore_procs\[/);
await runSelectedFixtures('Cleanup', BuildRoot);
