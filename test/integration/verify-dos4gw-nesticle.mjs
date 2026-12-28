import assert from 'node:assert/strict';
import { capturedTool, spawnSync, ownedDesktop } from '../support/integration-process.mjs';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { withPhysicalRuntimeStage } from './observation/runtime-package.mjs';
import { verifyNesticleFrames } from './check-nesticle-frames.mjs';

const { RuntimeRoot, Observer, FixtureRoot, ReportRoot, PifPath, MinimalEnvironment = '1' } =
    fixtureOptions(['RuntimeRoot', 'Observer', 'FixtureRoot', 'ReportRoot'], ['PifPath', 'MinimalEnvironment']);
assert(/^[01]$/.test(MinimalEnvironment), 'Expected --minimal-environment 0 or 1');
const out = freshEvidence('ReportRoot', ['--report-root', ReportRoot]);
const observer = fs.realpathSync(Observer);
const fixture = fs.realpathSync(FixtureRoot);
const pifTool = path.join(repo, 'assets/release/PIF.EXE');
const winpath = path.join(repo, 'assets/release/WINPATH.EXE');
const expected = {
    'DOS4GW.EXE': 'B8265123AC8A189637448618409EF3ECD2E9F3E1A47062C685A02240F688DEC1',
    'NESTICLE.EXE': '224E348E1FD5C11B16EF096FF5607C7C57C49D65FA7E4DBBC9B2A5C9C53E832B'
};
const guestFiles = Object.entries(expected).map(([name, hash]) => [path.join(fixture, name), hash]);
for (const [file, hash] of guestFiles) assert.equal(hashFile(file), hash, 'Fixture identity mismatch: ' + file);

function native(image, args, failure) {
    const result = spawnSync(image, args, { ...capturedTool, encoding: 'utf8', timeout: 10000 });
    if (result.error) throw result.error;
    assert.equal(result.status, 0, failure + ': ' + result.stderr.trim());
    return result.stdout;
}
function pifFields(file) {
    const fields = {};
    for (const line of native(pifTool, ['show', file], 'Cannot read PIF').split(/\r?\n/)) {
        const split = line.indexOf('=');
        if (split > 0) fields[line.slice(0, split).toUpperCase()] = line.slice(split + 1);
    }
    return fields;
}
function prepareShortcut(config, autoexec) {
    const pif = path.join(out, 'DOS4GW.PIF');
    fs.writeFileSync(autoexec, '@echo off\r\nPATH ' + fixture + '\\SYSTEM32\r\n', {flag: 'wx'});
    native(pifTool, ['create', pif, '--title', 'DOS4GW', '--program', path.join(fixture, 'DOS4GW.EXE'),
        '--directory', fixture, '--arguments', '', '--config', config,
        '--autoexec', autoexec, '--close-on-exit', '--w386-max-xms', '65535', '--nt31-flags', '1'],
        'Cannot create DOS4GW fixture shortcut');
    return pif;
}
await withPhysicalRuntimeStage(RuntimeRoot, observer, async (root, binary) => {
    // The two 64-byte PIF fields must not depend on package or report path depth.
    const config = path.join(binary, 'CONFIG.NT');
    const autoexec = path.join(root, 'DOS4GW.NT');
    const pif = PifPath ? fs.realpathSync(PifPath) : prepareShortcut(config, autoexec);
    const fields = pifFields(pif);
    assert.equal(fields.PROGRAM?.toLowerCase(), path.join(fixture, 'DOS4GW.EXE').toLowerCase(), 'PIF must select fixture DOS4GW');
    assert.equal(fields.DIRECTORY?.toLowerCase(), fixture.toLowerCase(), 'PIF must select the fixture directory');
    assert(!fields.ARGUMENTS && !fields['W386.ARGUMENTS'], 'PIF must have no preset arguments');
    const pifInputs = Object.fromEntries([pif, fields.CONFIG, fields.AUTOEXEC].map(file => [file, hashFile(file)]));
    if (!PifPath) {
        assert.deepEqual([path.dirname(fields.CONFIG), path.dirname(fields.AUTOEXEC)], [binary, root]);
        const source = path.resolve(RuntimeRoot, 'SYSTEM32/CONFIG.NT');
        pifInputs[source] = hashFile(source);
        assert.equal(pifInputs[config], pifInputs[source], 'Staged CONFIG.NT mismatch');
    }
    try {
        for (const [file, hash] of guestFiles) {
            const copy = path.join(root, path.basename(file));
            fs.copyFileSync(file, copy);
            assert.equal(hashFile(copy), hash, 'Fixture copy mismatch');
        }
        const target = path.join(root, 'DOS4GW.PIF');
        fs.copyFileSync(pif, target);
        const escapedFixture = fixture.replace(/[.*+?^$(){}|[\]\\]/g, '\\$&');
        for (const field of ['CONFIG', 'AUTOEXEC']) {
            const text = fs.readFileSync(fields[field], 'latin1').replace(new RegExp(escapedFixture, 'gi'), () => root);
            fs.writeFileSync(path.join(root, field + '.NT'), text, 'latin1');
        }
        native(winpath, ['relocate-file', target, fixture, root], 'Cannot relocate isolated PIF');
        native(pifTool, ['update', target, '--config', path.join(root, 'CONFIG.NT'),
            '--autoexec', path.join(root, 'AUTOEXEC.NT')], 'Cannot bind isolated PIF configuration');
        fs.writeFileSync(path.join(out, 'staged-pif.txt'), native(pifTool, ['show', target], 'Cannot verify isolated PIF'));
        writeJson(path.join(out, 'inputs.json'), { FixtureHashes: expected, PifInputs: pifInputs,
            PifPath: pif, MinimalEnvironment: MinimalEnvironment === '1' });
        fs.copyFileSync(path.join(root, 'product-system32-manifest.json'), path.join(out, 'runtime-manifest.json'));

        const env = MinimalEnvironment === '1' ? Object.fromEntries(['SystemRoot', 'WINDIR', 'COMSPEC', 'TEMP', 'TMP']
            .filter(name => process.env[name]).map(name => [name, process.env[name]])) : { ...process.env };
        if (MinimalEnvironment === '1') env.PATH = binary + ';' + path.join(process.env.SystemRoot, 'System32');
        Object.assign(env, {
            ...ownedDesktop,
            MVDM_OBSERVER_SHORT_HISTORY: '1',
            MVDM_OBSERVER_GRAPHICS_ESCAPE_WITNESS: '1'
        });
        const report = path.join(out, 'nesticle.txt');
        const args = [path.join(binary, 'run16.exe'), root, report, target, 'NESTICLE.EXE',
            '--observation-timeout-ms', '15000'];
        const result = await runOwned(observer, args, { env, timeout: 45000, stdout: path.join(out, 'observer.stdout.txt'),
            stderr: path.join(out, 'observer.stderr.txt') });
        writeJson(path.join(out, 'observer-process.json'), { ObserverPid: result.pid, Command: observer,
            Arguments: args, DeadlineSeconds: 45, Exit: result.exit });
        assert.equal(result.exit, 0, 'NESticle observer failed');
        const content = fs.readFileSync(report, 'utf8');
        const optionalText = name => fs.existsSync(name) ? fs.readFileSync(name, 'utf8') : '';
        assert.doesNotMatch(optionalText(report + '.console.txt'), /DOS\/4GW (fatal )?error|exception 0Dh/i);
        const live = optionalText(report + '.timeout-live.txt');
        assert.doesNotMatch(live, /^window pid=\d+ visible=1 class=#32770\b/m, 'A visible error or modal dialog remains');
        assert.match(content, /^result=timeout\r?$/m);
        assert.match(live, /^window pid=\d+ visible=1 class=LibKvmWindow\b/m, 'Expected a live graphics window');
        const witness = optionalText(report + '.graphics-witness.txt');
        assert.match(witness, /capture-and-input=pass/, 'Graphics capture or scoped Escape input failed: ' + witness.trim());
        fs.writeFileSync(path.join(out, 'frame-check.txt'), verifyNesticleFrames(report) + '\n');
        console.log('PASS DOS4GW NESticle renders its menu and responds to Escape');
    } finally {
        for (const [file, hash] of [...guestFiles, ...Object.entries(pifInputs)]) {
            assert.equal(hashFile(file), hash, 'Original DOS4GW fixture or PIF input changed: ' + file);
        }
    }
});
