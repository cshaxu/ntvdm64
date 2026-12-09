import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, repo } from '../../support/fixture-process.mjs';
import { runSelectedFixtures } from './verify-wow-selected-fixtures.mjs';

const { RepositoryRoot = repo, XpRoot = 'O:/repos.external/winxpscodes', InputOnly = '0', ProbeOnly = '0', BuildRoot } =
    fixtureOptions([], ['RepositoryRoot', 'XpRoot', 'InputOnly', 'ProbeOnly', 'BuildRoot']);
assert(/^[01]$/.test(InputOnly) && /^[01]$/.test(ProbeOnly), 'InputOnly and ProbeOnly require 0 or 1');
if (InputOnly === '0') {
    const original = execFileSync('git.exe', ['-C', XpRoot, 'show', '7e945f1167eb589f1d451d54b9a561877feceea9'],
        { encoding: 'utf8', windowsHide: true, timeout: 30000 }).replaceAll('\r\n', '\n');
    const mirror = fs.readFileSync(path.join(RepositoryRoot, 'src/non-mvdm/base/ntos/ex/probe.c'), 'utf8').replaceAll('\r\n', '\n');
    const marker = 'VOID\nProbeForWrite (';
    assert(original.includes(marker) && mirror.includes(marker), 'Pinned or current probe body unavailable');
    assert(mirror.slice(mirror.indexOf(marker)).trimEnd() === original.slice(original.indexOf(marker)).trimEnd(),
        'Unregistered XP-owner body change: ProbeForWrite / ProbeForRead');
    console.log('XP SP1 owner bodies verified: ProbeForWrite / ProbeForRead');
}
if (ProbeOnly === '0') {
    await runSelectedFixtures('Input', BuildRoot && BuildRoot + '-input');
    if (InputOnly === '0') await runSelectedFixtures('Class', BuildRoot && BuildRoot + '-class');
}
