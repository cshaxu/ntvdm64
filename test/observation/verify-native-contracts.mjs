import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { buildFixture, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from './fixture-process.mjs';

import { verifyWowRegistration } from './verify-wow32-registration-surface.mjs';

const observation = 'test/observation/';
const profiles = {
    'wow-shell-callback': {
        cache: 'msvc-x86-release/wow32', evidence: true, inOutput: true, timeout: 30000,
        frozenInputs: ['src/compat/wow_shell_callback.c', 'test/adapter-mvdm-host-out/wow/wow_shell_scope_fixture.c',
            observation + 'wow_shell_callback_probe.c'],
        generatedInputs: ['shell-callback-profile.txt'],
        identityInputs: [path.join(process.env.SystemRoot || 'C:/Windows', 'SysWOW64/shell32.dll')],
        cases: ['adapter', 'adapter-outer', 'native', 'native-outer'].map(name => ({
            image: 'shell-callback-' + name, name, outputs: [name + '-native-fallback.txt'],
            markers: [
                /PASS modern WOWShellExecute/,
                ...(name.startsWith('adapter') ? [/PASS actual adapter/] : []),
                ...(name === 'adapter' ? [/PASS actual adapter exception propagation/] : []),
                ...(name.endsWith('outer') ? [/PASS provider invoked again after outer unwind/] : [])
            ]
        }))
    },
    'wow-bitmap': {
        cache: 'msvc-x86-release/wow32', evidence: true, inOutput: true, timeout: 60000,
        cases: [
            { image: 'bitmap-binding', name: 'binding-run', markers: [/WOW_BITMAP_BINDING_OK/,
                /WOW_BITMAP_THUNK_NATIVE_CHAIN_OK bytes=98304 pixels=2 rejected=1 leaks=0/] },
            { image: 'bitmap-binding_failure', name: 'binding_failure-run', marker: /WOW_BITMAP_BINDING_FAILURE_OK/ }
        ],
        report: () => verifyWowRegistration(repo)
    },
    'wow-gdi-alias': {
        architectures: ['x86', 'x64'], inOutput: true, evidence: true, timeout: 30000,
        cases: [{ image: 'wow-gdi-alias', marker: /WOW_GDI_ALIAS errors=0/ }]
    },
    'wow-public-memory-abi': {
        cache: 'msvc-x86-release/wow32', evidence: true, cases: [],
        generatedPaths: ['public-memory-abi-object.txt'],
        frozenInputs: ['test/adapter-mvdm-host-out/wow/wow_public_memory_abi_fixture.c'],
        note: 'WOW_PUBLIC_MEMORY_ABI_OK (production /Gz compilation only)'
    },
    'wow-registry-shutdown': {
        cache: 'msvc-x86-release/wow32', evidence: true, timeout: 30000,
        generatedPaths: ['registry-shutdown-provider.txt'],
        frozenInputs: ['test/compat/wow_registry_shutdown_fixture.c'],
        cases: [{ image: 'registry-shutdown', name: 'fixture', copyAs: 'fixture.exe',
            marker: /WOW_REGISTRY_POPULATED_SHUTDOWN_OK/ }]
    },
    'wow-callback-cost-unit': {
        evidence: true, inOutput: true, timeout: 30000,
        frozenInputs: ['fixture.c', 'data.h', 'instrument.h', 'dispatch.h', 'probe.h']
            .map(suffix => observation + 'wow_callback_cost_' + suffix),
        cases: [{ image: 'wow-callback-cost-unit', name: 'fixture', copyAs: 'fixture.exe', args: ['--control'],
            marker: /CALLBACK_COST_UNIT errors=0 nested=1 exact_result_error=1 rejection=1 exception=1 untracked=1 readonly=1 overflow=1 negative_states=9 negative_identities=3 handles=([0-9]+)\/\1 phase_tls=1/ }]
    },
    'wow-page-cost-unit': {
        evidence: true, inOutput: true, timeout: 15000,
        frozenInputs: ['fixture.c', 'data.h', 'probe.h', 'instrument.h'].map(suffix => observation + 'wow_page_cost_' + suffix),
        cases: [{ image: 'wow-page-cost-unit', name: 'fixture', copyAs: 'ntvdm.exe', args: ['--control'],
            marker: /PASS nested inclusive counters, LastError, real read-only snapshot and five rejected diagnostic identities\/states/ }]
    },
    'wow-accelerator': {
        evidence: true, inOutput: true, timeout: 30000,
        frozenInputs: ['src/mvdm-host/wow32/waccel.c'],
        generatedInputs: ['accel-create32.inc', 'accel-alias.inc'],
        cases: [
            { image: 'wow-accelerator-call', name: 'call', marker: /WOW_ACCEL_CREATE32 errors=0 entries=2 partial_tail=1/ },
            { image: 'wow-accelerator-alias', name: 'alias', marker: /WOW_ACCEL_ALIAS_RETIRE errors=0 flags=2 destroys=2/ }
        ]
    },
    'wow-controlled-boundaries': {
        cases: [
            { image: 'wow-boundary-clipboard', name: 'clipboard', args: ['--expect-fixed'],
                marker: /cases=30 strict=1 failures=0/ },
            { image: 'wow-boundary-keyboard', name: 'keyboard', args: ['--controlled'], marker: /cases=7 failures=0/ }
        ],
        frozenInputs: ['src/mvdm-host/wow32/wuclip.c', 'src/mvdm-host/wow32/wkbman.c'],
        generatedInputs: ['selected-set-clipboard.inc', 'selected-keyboard.inc'],
        evidence: true
    },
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
    },
    'wow-dde': {
        cases: Object.entries({
            // The invalid empty-list deletion case was retired in 277ca306a.
            alias: /DDE_ALIAS cases=95 errors=0 nodes=0 guest_proof=0 transport_proof=0/,
            execute: /DDE_EXECUTE cases=38 errors=0 modes=7 guest_proof=0/,
            conversion16: /conversion16_errors=0 guest_proof=0/,
            conversion32: /conversion32_errors=0 guest_proof=0/
        }).map(([name, marker]) => ({ name, image: 'wow-dde-' + name, marker, reject: /^FAIL /m })),
        evidence: true, inOutput: true, timeout: 30000
    },
    'wow-copydata-lifetime': {
        cases: [{ image: 'wow-copydata-lifetime', name: 'body', copyAs: 'unit.exe', markers: [
            /COPYDATA_LIFETIME errors=0 scenarios=59 directions=2 stages=4 nested=1 immutable_release=1 exception=2 thread_status=1 hook_roles=2 filter_nested_different=1 embedded_headers=2 filter_output_rollback=1 guest_proof=0/i,
            /FILTER_SELECTOR cases=14 entry_values=2 modes=7 errors=0 guest_proof=0/i,
            /QUEUE_SELECTOR cases=18 owners=3 modes=3 errors=0 full_queue_proof=0 guest_proof=0/i
        ] }],
        generatedInputs: ['copydata_exact_body.h', 'queue_selector_intervals.h'],
        evidence: true, inOutput: true, timeout: 30000
    },
    'wow-common-dialog': {
        cases: [
            { image: 'wow-common-dialog-boundary', name: 'body', copyAs: 'unit.exe', marker: /COMMON_DIALOG_BOUNDARIES errors=0 leaves=7 scenarios=42 guest_proof=0/i },
            { image: 'wow-common-dialog-reference', name: 'native-reference', copyAs: 'native.exe', marker: /NATIVE_COMMDLG_REFERENCE_RESULT errors=0 modes=2/i }
        ],
        frozenInputs: ['src/compat/wow_common_dialog_calls.c', 'test/observation/wow_common_dialog_calls_fixture.c',
            'test/observation/wow_native_common_dialog_reference.c'],
        generatedInputs: ['common_dialog_exact_body.h'],
        evidence: true, inOutput: true, timeout: 30000
    },
    'wow-hook-native-binding': {
        cases: [{ image: 'wow-hook-native-binding', name: 'fixture', copyAs: 'fixture.exe', args: ['--boundary'],
            marker: /WOW_HOOK_NATIVE_BOUNDARY errors=0 calls=24 local=17 global=1 invalid=1 null=1 mismatch=1 callback=1 dead=1 foreign=1 handles=([0-9]+)\/\1/i }],
        frozenInputs: ['test/compat/wow_hook_native_binding_fixture.c', 'src/compat/wow_hook_native_binding.c',
            'src/compat/include/wow_hook_native_binding.h'],
        note: 'Unit argument seam only; real native/USER16 hook execution remains required.',
        evidence: true, inOutput: true, timeout: 30000
    },
    'wow-hard-error-decoder': {
        cases: [{ image: 'wow-hard-error-decoder', name: 'fixture', copyAs: 'fixture.exe',
            marker: /PASS source-slot\/default\/cancel decoder contract/i, count: [/^PASS /gm, 6] }],
        identityInputs: ['src/ntvdm-exe/win32/wow_hard_error_dialog.c', 'src/ntvdm-exe/win32/wow_hard_error_decoder.c',
            'src/ntvdm-exe/win32/wow_hard_error_dialog.h', 'test/adapter-mvdm-host-out/wow/wow_hard_error_request_fixture.c',
            'test/adapter-mvdm-host-out/wow/wow_hard_error_decoder_fixture.c'],
        evidence: true, inOutput: true, timeout: 30000
    },
    'wow-winsock-provider': {
        cases: [{ image: 'wow-winsock-provider', name: 'probe', copyAs: 'probe.exe', markerOnStderr: true,
            marker: /WINSOCK_PROVIDER result=0 stage=restore hook calls=[1-9]\d* foreign=0 outside_blocking=0 cancel=0 error=0/i }],
        identityInputs: ['test/observation/wow_winsock_provider_probe.c',
            ...['wsock32.dll', 'ws2_32.dll'].map(file => path.join(process.env.SystemRoot || 'C:/Windows', 'SysWOW64', file))],
        evidence: true, timeout: 20000
    },
    'wow-owned-read': {
        cases: [{ image: 'wow-owned-read', name: 'body', copyAs: 'unit.exe', args: ['--fast'], requireX86: true,
            marker: /OWNED_VIEW_READ errors=0 selected=fast /i }],
        frozenInputs: ['src/compat/mvdm_softpc_wow_page_domain.c', 'test/observation/wow_owned_view_read_fixture.c'],
        generatedInputs: ['owned_view_read_body.h'],
        evidence: true, inOutput: true, timeout: 30000
    },
    'wow-parameter-map': {
        cases: [{ image: 'wow-parameter-map', name: 'body', copyAs: 'unit.exe',
            marker: /PARAMETER_MAP failures=0 scenarios=\d+ reverse=148 buffer=84 forward=72/i }],
        frozenInputs: [
            ...['wow.h', 'wowusr.h', 'wowcmpat.h'].map(file => 'src/mvdm-host/inc/' + file),
            ...['walias.h', 'wmdisp32.h', 'wparam.h', 'wcall16.h', 'wparam.c', 'wmsg16.c',
                'wmsgcb.c', 'wmdisp32.c', 'wcntl32.c', 'wuwind.c'].map(file => 'src/mvdm-host/wow32/' + file),
            'src/non-mvdm/public/internal/windows/inc/wowuserp.h',
            ...['wow_message_lifetime.h', 'wow_message_progress.h', 'wow_control_message_abi.h'].map(file => 'src/compat/include/' + file),
            'test/observation/wow_parameter_map_fixture.c'
        ],
        generatedInputs: ['parameter_types.h', 'parameter_map_records.h', 'parameter_cache.h', 'parameter_exact.h']
            .map(file => 'parameter-map/' + file),
        note: 'Selected original release cache and exact extracted bodies with actual finalizer; lower services doubled.',
        evidence: true, inOutput: true, timeout: 30000
    }
};

async function runProfile(name, profile, out) {
    const architectures = profile.architectures ?? ['x86'];
    for (const arch of architectures) {
        const dual = architectures.length > 1;
        const buildLog = path.join(out, dual ? arch + '-build.log' : 'build.log');

        const snapshot = files => Object.fromEntries(files.map(file => [file, hashFile(file)]));
        const frozen = profile.evidence
            ? snapshot([fileURLToPath(import.meta.url), ...(profile.frozenInputs ?? []).map(file => path.join(repo, file))])
            : {};
        const built = await buildFixture([arch, name], { stdout: buildLog });
        assert.equal(built.exit, 0, name + ' build failed; see ' + buildLog);
        const cache = path.join(repo, 'build/.ninja', profile.cache ?? (profile.worker ? 'msvc-x86-release/worker' : 'fixtures-' + arch));

        const locators = (profile.generatedPaths ?? []).map(file => path.join(cache, file));
        const selected = locators.map(file => fs.realpathSync(fs.readFileSync(file, 'utf8').trim()));
        const frozenGenerated = snapshot([...(profile.generatedInputs ?? []).map(file => path.join(cache, file)), ...locators, ...selected]);
        if (profile.evidence) {
            writeJson(path.join(out, 'inputs.json'), {
                ...frozen, ...frozenGenerated,
                ...snapshot((profile.identityInputs ?? []).map(file => path.resolve(repo, file)))
            });
        }
        for (const verify of profile.cases) {
            const label = dual ? arch : verify.name ?? verify.image;
            const stdout = path.join(out, label + '.txt');
            const stderr = profile.inOutput || verify.markerOnStderr ? path.join(out, label + '.err') : undefined;
            const builtImage = path.join(cache, verify.image + '.exe');
            const image = verify.copyAs ? path.join(out, verify.copyAs) : builtImage;
            if (verify.copyAs) fs.copyFileSync(builtImage, image, fs.constants.COPYFILE_EXCL);
            if (verify.requireX86) {
                const bytes = fs.readFileSync(image);
                assert.equal(bytes.readUInt16LE(bytes.readUInt32LE(60) + 4), 0x14c, 'Expected a Win32 x86 fixture');
            }
            if (profile.evidence) writeJson(path.join(out, label + '.identity.json'), snapshot([image]));
            const args = [
                ...(verify.args ?? []),
                ...(verify.inputs ?? []).map(file => path.join(cache, file)),
                ...(verify.outputs ?? []).map(file => path.join(out, file))
            ];
            const result = await runOwned(image, args, {
                cwd: profile.inOutput ? out : repo,
                stdout, stderr,
                timeout: profile.timeout
            });
            if (profile.evidence) writeJson(path.join(out, label + '.process.json'), { image, args, timeout: profile.timeout, ...result });
            if (verify.recordExit || profile.evidence) fs.writeFileSync(path.join(out, label + '.exit'), String(result.exit) + '\n');
            const text = fs.readFileSync(stdout, 'utf8');
            process.stdout.write(text);
            assert.equal(result.exit, 0, verify.image + ' failed; see ' + stdout);
            const witness = verify.markerOnStderr ? fs.readFileSync(stderr, 'utf8') : text;
            for (const marker of verify.markers ?? (verify.marker ? [verify.marker] : [])) {
                assert.match(witness, marker, 'Expected witness missing: ' + verify.image);
            }
            if (verify.reject) assert.doesNotMatch(witness, verify.reject, 'Unexpected failure: ' + verify.image);
            if (verify.count) {
                const [pattern, count] = verify.count;
                assert.equal([...witness.matchAll(pattern)].length, count, 'Incomplete results: ' + verify.image);
            }
            if (verify.lineCount) assert.equal([...text.matchAll(/^case=/gm)].length, verify.lineCount, 'Incomplete converter results');
        }
        for (const [file, hash] of Object.entries({ ...frozen, ...frozenGenerated })) {
            assert.equal(hashFile(file), hash, 'Fixture input changed: ' + file);
        }
    }
    if (profile.report) writeJson(path.join(out, 'registration.json'), profile.report());
    if (profile.evidence) writeJson(path.join(out, 'result.json'), { passed: true, scope: profile.note ?? name });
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
const { Suite, OutputRoot, Architecture } = fixtureOptions(['Suite', 'OutputRoot'], ['Architecture']);
const selected = Suite === 'all' ? names : Suite.split(',');
assert(selected.every(name => names.includes(name)) && new Set(selected).size === selected.length, 'Choose suites from: ' + names.join(', '));
assert(!Architecture || (selected.every(name => profiles[name]?.architectures?.includes(Architecture))), 'Architecture unsupported by suite');
const output = freshEvidence('OutputRoot', ['--output-root', path.resolve(repo, OutputRoot)]);
for (const name of selected) {
    const destination = selected.length > 1 ? path.join(output, name) : output;
    if (destination !== output) fs.mkdirSync(destination);
    if (name === 'wow-user-declarations') await userDeclarations(destination);
    else await runProfile(name, Architecture ? { ...profiles[name], architectures: [Architecture] } : profiles[name], destination);
}
