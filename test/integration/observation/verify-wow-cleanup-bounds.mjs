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
const owner = read('src/non-mvdm/windows/core/ntuser/kernel/cleanup.c');
const fields = read('src/compat/include/wow_cleanup_bindings.h');
for (const contract of ['for (iSel = ICLS_BUTTON; iSel < ICLS_MAX; iSel++)', 'if (iSel == ICLS_MAX)']) {
    assert(xp.includes(contract) && owner.includes(contract), 'XP class lookup bound changed: ' + contract);
}
const selectedUser = read('src/non-mvdm/windows/core/ntuser/inc/user.h');
const limit = /^#define ICLS_MAX\s+(\d+)\b/m.exec(selectedUser)?.[1];
const xpLimit = /^#define ICLS_MAX\s+(\d+)\b/m.exec(original('inc/user.h'))?.[1];
assert(limit && xpLimit === limit, 'Selected class limit differs from XP');
for (const array of ['atomSysClass', 'restore_procs']) assert(fields.includes(array + '[' + limit + '];'), 'Class array extent differs: ' + array);
assert.equal([...owner.matchAll(/if \(!DestroyClass\(ppcls\)\)\s*\{\s*context->object_release_failed = TRUE;\s*return;/g)].length,
    2, 'Both failed unlink paths must stop traversal');
await runSelectedFixtures('Cleanup', BuildRoot);
