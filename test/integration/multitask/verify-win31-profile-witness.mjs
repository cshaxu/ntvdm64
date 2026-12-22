import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, hashFile, repo, runOwned, writeJson } from '../../support/fixture-process.mjs';
import { freshGuestProbePath, prepareGuestProbeCopy, removeGuestProbeCopy } from '../prepare-guest-probe-copy.mjs';
import { runGuestCommand, runPreparedWindowsDesktop } from '../run-prepared-windows-desktop.mjs';

const { Witness, PackageRoot, InstallSource, Observer, OutputRoot, Case = '386-dosonly0',
    ExpectUnwrittenProfile = '0' } = fixtureOptions(['Witness', 'PackageRoot', 'InstallSource', 'Observer', 'OutputRoot'],
    ['Case', 'ExpectUnwrittenProfile']);
assert(['profile', 'dde'].includes(Witness), 'Expected profile or dde witness');
assert(/^(std|386)-dosonly[01]$/.test(Case) && (Witness === 'dde' || Case.startsWith('386-')), 'Unsupported witness profile');
assert(/^[01]$/.test(ExpectUnwrittenProfile) && (Witness === 'dde' || ExpectUnwrittenProfile === '0'), 'Invalid baseline control');

const templateRoot = 'O:\\tmp\\n64\\q31';
const install = freshGuestProbePath('31', InstallSource);
const out = path.resolve(OutputRoot);
const release = path.join(repo, 'assets/release');
assert(!fs.existsSync(install) && !fs.existsSync(out), 'Use fresh guest and evidence paths');
const guest = name => path.join(install, name);
const log = name => path.join(out, name);
const read = name => fs.readFileSync(guest(name));
const archive = name => fs.copyFileSync(guest(name), log(path.basename(name)));

function verifyProfile() {
    const result = read('PATCH/APITEST.BIN');
    archive('PATCH/APITEST.BIN');
    archive('PATCH/DIRECT.BIN');
    assert.equal(result.length, 18, 'Wrong profile witness size');
    const words = Array.from({ length: 9 }, (_, i) => result.readUInt16LE(i * 2));
    assert.equal(words[0], 1);
    assert.equal(words[2], 1);
    assert.notEqual(words[4], 0xffff);
    assert.deepEqual(words.slice(5), [0, 4, 0, 4], 'Incorrect file read/write counts');
    for (const name of ['PROGMAN.INI', 'PTEST.INI']) {
        archive(name);
        const group = 'Group1=' + guest('MAIN.GRP');
        assert(read(name).toString('latin1').split(/\r?\n/).some(line => line.trimEnd().toUpperCase() === group.toUpperCase()),
            'Missing written group in ' + name);
    }
    assert.equal(read('PATCH/DIRECT.BIN').toString('ascii'), 'PASS');
    return { words, direct: 'PASS' };
}

async function verifyDde() {
    const expectedItems = {
        'DDEMAIN.GRP': 'WINFILE.EXE',
        'DDEACC.GRP': 'NOTEPAD.EXE',
        'DDEGAME.GRP': 'WINMINE.EXE',
        'DDESTART.GRP': null,
    };
    archive('PROGMAN.INI');
    archive('PATCH/DDE.BIN');
    const result = read('PATCH/DDE.BIN');
    assert.equal(result.length, 8);
    assert.equal(result.readUInt16LE(0), 6, 'Wrong DDE conversation count');
    assert.equal(result.readUInt16LE(2), 7, 'Wrong DDE transaction count');
    const groups = Object.keys(expectedItems);
    for (const [group, item] of Object.entries(expectedItems)) {
        const file = 'PATCH/' + group;
        archive(file);
        const dump = log(group + '.txt');
        assert.equal((await runOwned(path.join(release, 'GRP.EXE'), ['show', guest(file)], { stdout: dump })).exit, 0, 'Invalid group ' + group);
        if (item) assert(fs.readFileSync(dump, 'latin1').split(/\r?\n/).some(line => line.trimEnd().toUpperCase().endsWith(item)), 'Missing ' + item + ' in ' + group);
    }
    const ini = read('PROGMAN.INI').toString('latin1');
    const entries = Array.from(ini.matchAll(/^Group\d+[ \t]*=[ \t]*([^\r\n]+)/gim), match => match[1].trimEnd().toUpperCase());
    const linked = groups.filter(group => entries.some(entry => entry.endsWith(group)));
    if (ExpectUnwrittenProfile === '1') {
        assert.equal(ini.length, 0, 'Baseline did not leave the profile empty');
        assert.equal(linked.length, 0);
    } else {
        assert.deepEqual(linked, groups, 'DDE groups are not all referenced by the profile');
    }
    return { conversations: result.readUInt16LE(0), transactions: result.readUInt16LE(2), groups, linked };
}

let copy;
try {
    copy = await prepareGuestProbeCopy({ Version: '31', InstallSource, InstallRoot: install, OutputRoot: out,
        DriverImage: path.join(release, 'mltitask.386'), InstanceDriver: path.join(release, 'insignia.386') });
    await runGuestCommand('prepare-guest-witness', [install, out, Witness, 'empty-profile'], out, 'profile-preparation.log');
    await runGuestCommand('select-guest-launch', [install, out, '31', Case.at(-1), '0', 'install',
        Case.startsWith('std-') ? '1' : '2'], out, 'select.log');
    const image = log(Witness + '.exe');
    // The probe strings have fixed lengths, including the DDE transaction payloads.
    const template = fs.readFileSync(image).toString('latin1');
    assert.equal(install.length, templateRoot.length);
    assert.equal(template.split(templateRoot + '\\').length - 1, Witness === 'profile' ? 3 : 8, 'Unexpected witness paths');
    fs.writeFileSync(image, template.replaceAll(templateRoot + '\\', () => install + '\\'), 'latin1');
    const matrix = await runPreparedWindowsDesktop({ PackageRoot, InstallRoot: install, Observer, OutputRoot: log('runtime'),
        Case, WindowsProbeImage: log(Witness + '.exe') });
    const result = Witness === 'profile' ? verifyProfile() : await verifyDde();
    writeJson(log('result.json'), { witness: Witness, matrix, result });
} finally {
    try {
        for (const row of copy?.Original ?? []) {
            assert.equal(hashFile(copy.Source + row.path), row.sha256, 'Source changed: ' + row.path);
        }
    } finally {
        removeGuestProbeCopy(install, out, InstallSource);
    }
}
console.log('PASS Win3.1 ' + Witness + ' witness: ' + Case);
