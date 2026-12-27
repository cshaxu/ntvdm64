import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import { fixtureOptions } from '../../support/fixture-process.mjs';

// Historical XP reference only. The live class contract runs in wow-guest-controls.
const { XpRoot } = fixtureOptions(['XpRoot']);
const revision = 'a2f6d7c93aa4f11efc51147566d5961c59a8ef89:Source/XPSP1/NT/windows/core/ntuser/';
const original = file => execFileSync('git.exe', ['-C', XpRoot, 'cat-file', 'blob', revision + file],
    { encoding: 'utf8', windowsHide: true, timeout: 30000 });
const xp = original('kernel/cleanup.c');
for (const contract of ['for (iSel = ICLS_BUTTON; iSel < ICLS_MAX; iSel++)', 'if (iSel == ICLS_MAX)'])
    assert(xp.includes(contract), 'XP class lookup bound changed: ' + contract);
