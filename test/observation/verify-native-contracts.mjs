import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildFixture, fixtureOptions, freshEvidence, hashFile, repo, runOwned } from './fixture-process.mjs';

const profiles = {
    'redir-contracts': {
        cases: [
            { image: 'dlc-event' }, { image: 'redir-queue' },
            { image: 'redir-loader', inputs: ['redir-loader-provider.dll'] }
        ],
        note: 'Queue case characterizes the existing allocation-failure exception.'
    },
    'wow-dib-contracts': {
        cases: ['failure_cleanup', 'retirement'].map(name => ({ image: 'wow-dib-' + name, name })),
        inOutput: true, timeout: 10000
    },
    'wow-provider-contracts': {
        cases: ['spool_failure', 'spool_loader_failure', 'winsock_rundown'].map(name => ({
            image: 'wow-provider-' + name, name
        })),
        inOutput: true, timeout: 10000
    },
    'wow-font-contracts': {
        cases: ['glyph', 'etm', 'etm-native', 'tracking', 'tracking-search'].map(name => ({
            image: 'wow-font-' + name, name
        }))
    },
    'wow-metafile-host': {
        cases: [{ image: 'wow-metafile-host', name: 'result', outputs: ['roundtrip.wmf'], marker: /WOW_METAFILE_PUBLIC_HOST_OK/i }]
    },
    'wow-session-contracts': { cases: [{ image: 'wow-session-binding' }, { image: 'wow-runtime-independent' }] },
    'wow-file-contracts': {
        cases: [
            { image: 'wow-file-file_attributes_cleanup' },
            { image: 'wow-file-known_dll' },
            { image: 'wow-file-module_filename_boundary' },
            ...[16, 32].map(width => ({
                image: 'wow-dde-conversion' + width,
                marker: new RegExp('conversion' + width + '_errors=0 guest_proof=0', 'i'),
                lineCount: 4
            }))
        ],
        inOutput: true, timeout: 30000
    },
    'native-hook-packet': {
        cases: [{ image: 'native-hook-packet' }],
        architectures: ['x86', 'x64']
    },
    'netlib-packstr': {
        cases: [{ image: 'netlib-packstr', name: 'result', recordExit: true }],
        worker: true, inOutput: true, timeout: 10000
    },
    'ccpu-event-consumers': {
        cases: [{ image: 'ccpu-event-consumers', name: 'result', recordExit: true }],
        worker: true, inOutput: true, timeout: 10000
    }
};

async function runProfile(name, profile, out) {
    const architectures = profile.architectures ?? ['x86'];
    for (const arch of architectures) {
        const dual = architectures.length > 1;
        const buildLog = path.join(out, dual ? arch + '-build.log' : 'build.log');
        const built = await buildFixture([arch, name], { stdout: buildLog });
        assert.equal(built.exit, 0, name + ' build failed; see ' + buildLog);
        const cache = path.join(repo, 'build/.ninja', profile.worker ? 'msvc-x86-release/worker' : 'fixtures-' + arch);
        for (const verify of profile.cases) {
            const label = dual ? arch : verify.name ?? verify.image;
            const stdout = path.join(out, label + '.txt');
            const args = [
                ...(verify.inputs ?? []).map(file => path.join(cache, file)),
                ...(verify.outputs ?? []).map(file => path.join(out, file))
            ];
            const result = await runOwned(path.join(cache, verify.image + '.exe'), args, {
                cwd: profile.inOutput ? out : repo,
                stdout, stderr: profile.inOutput ? path.join(out, label + '.err') : undefined,
                timeout: profile.timeout
            });
            if (verify.recordExit) fs.writeFileSync(path.join(out, label + '.exit'), String(result.exit) + '\n');
            const text = fs.readFileSync(stdout, 'utf8');
            process.stdout.write(text);
            assert.equal(result.exit, 0, verify.image + ' failed; see ' + stdout);
            if (verify.marker) assert.match(text, verify.marker, 'Expected witness missing: ' + verify.image);
            if (verify.lineCount) assert.equal([...text.matchAll(/^case=/gm)].length, verify.lineCount, 'Incomplete converter results');
        }
    }
    if (profile.note) console.log(profile.note);
    console.log('PASS ' + name);
}

async function userDeclarations(out) {
    const layout = await buildFixture(['x86', 'wow-user-declarations'], { stdout: path.join(out, 'layout.log') });
    assert.equal(layout.exit, 0, 'Original layouts or multipass pointer identity failed');
    const overflow = path.join(out, 'overflow.log');
    const negative = await buildFixture(['x86', 'wow-user-capacity-overflow'], { stdout: overflow });
    assert.notEqual(negative.exit, 0, 'Original capacity overflow was accepted');
    assert.match(fs.readFileSync(overflow, 'utf8'), /The size of the function array is greater than the allocated storage/i);
    const sources = ['src/non-mvdm/windows/core/ntuser/inc/user.h', 'test/opennt-host/user_declarations.c',
        'build/.ninja/msvc-x86-release/wow32/user-capacity-overflow.c'];
    const rows = ['"Algorithm","Hash","Path"'];
    for (const source of sources) {
        const file = path.join(repo, source);
        rows.push(['SHA256', hashFile(file), file].map(value => '"' + value.replaceAll('"', '""') + '"').join(','));
    }
    fs.writeFileSync(path.join(out, 'inputs.csv'), rows.join('\r\n') + '\r\n');
    console.log('PASS original USER layouts, multipass pointer identity and overflow rejection');
}

const names = [...Object.keys(profiles), 'wow-user-declarations'];
const { Suite, OutputRoot } = fixtureOptions(['Suite', 'OutputRoot']);
assert(Suite === 'all' || names.includes(Suite), 'Choose all or one of: ' + names.join(', '));
const output = freshEvidence('OutputRoot', ['--output-root', path.resolve(repo, OutputRoot)]);
for (const name of Suite === 'all' ? names : [Suite]) {
    const destination = Suite === 'all' ? path.join(output, name) : output;
    if (Suite === 'all') fs.mkdirSync(destination);
    if (name === 'wow-user-declarations') await userDeclarations(destination);
    else await runProfile(name, profiles[name], destination);
}
