import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';
import { buildEnvironment, cmdLine, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../../support/fixture-process.mjs';

const defaultCache = path.join(repo, 'build/.ninja/msvc-x86-release/call-boundaries-native');
const {
    EvidenceRoot, RepositoryRoot = repo, BuildRoot = defaultCache, StyleNotificationResearch = '0',
    DialogNativeOwnerResearch = '0', ClassAddressResearch = '0',
    VsDevCmd = process.env.NTVDM_VSDEVCMD ?? 'C:/Program Files (x86)/Microsoft Visual Studio/2022/BuildTools/Common7/Tools/VsDevCmd.bat'
} = fixtureOptions(['EvidenceRoot'], [
    'RepositoryRoot', 'BuildRoot', 'StyleNotificationResearch', 'DialogNativeOwnerResearch', 'ClassAddressResearch', 'VsDevCmd'
]);
const research = [
    [StyleNotificationResearch, 'wow_style_notification_probe', 'style-notification-research'],
    [DialogNativeOwnerResearch, 'wow_dialog_native_owner_probe', 'dialog-native-owner-research'],
    [ClassAddressResearch, 'wow_class_address_owner_probe', 'class-address-research']
];
const selected = research.filter(([flag]) => flag === '1').map(([, name]) => name);
const buildTarget = research.find(([flag]) => flag === '1')?.[2] ?? 'wow-controls';
assert(research.every(([flag]) => /^[01]$/.test(flag)) && selected.length <= 1, 'Select one research cohort');
assert.equal(fs.realpathSync(RepositoryRoot), fs.realpathSync(repo), 'Use the repository containing this test runner');
assert.equal(path.resolve(BuildRoot), defaultCache, 'Use the canonical native control fixture cache');
const root = freshEvidence('EvidenceRoot', ['--evidence-root', EvidenceRoot]);
const report = name => path.join(root, name);
const toolchain = fs.realpathSync(VsDevCmd);
const results = [];
const sources = ['src/wow32-dll', 'src/non-mvdm/windows/core/ntuser', 'src/compat', 'test/compat', 'test/wow32-dll/source',
    'test/non-mvdm/windows/core/ntuser',
    'test/non-mvdm/base/ntos/ex',
    'test/integration/wow-controls', 'test/integration/observation/wow_class_address_owner_probe.c',
    'test/integration/observation/wow_button_focus_service_probe.c',
    'test/integration/observation/wow_style_notification_probe.c',
    'test/integration/observation/wow_cpd_class_normalization_probe.c',
    'test/support/wow_window_access_unreached.h', 'test/support/wow_control_entry_fixture_provider.h', 'tools/build/wow-controls', 'tools/build-fixtures.cmd'];

function gitFiles(flags) {
    return execFileSync('git.exe', ['-C', repo, 'ls-files', '-z', ...flags, '--', ...sources], {
        encoding: 'utf8', windowsHide: true, timeout: 30000, maxBuffer: 16 * 1024 * 1024
    }).split('\0').filter(Boolean);
}

function saveHashes(file, paths) {
    const header = '"Algorithm","Hash","Path"';
    const rows = paths.map(input => '"SHA256","' + hashFile(input) + '","' + input.replaceAll('"', '""') + '"');
    fs.writeFileSync(file, [header, ...rows, ''].join('\n'));
}

let exit = 1;
try {
    const build = await runOwned(process.env.ComSpec || 'cmd.exe', [
        '/d', '/v:off', '/s', '/c', cmdLine(path.join(repo, 'tools/build-fixtures.cmd'), ['x86', buildTarget])
    ], {
        stdout: report('build.log'), timeout: 900000, windowsVerbatimArguments: true,
        env: { ...await buildEnvironment('x86', toolchain), NTVDM_VSDEVCMD: toolchain }
    });
    assert.equal(build.exit, 0, 'Native WOW control build failed');
    const deleted = new Set(gitFiles(['-d']));
    fs.writeFileSync(report('source-deleted-paths.txt'), [...deleted].join('\n') + '\n');
    const inputs = [...new Set(gitFiles(['-co', '--exclude-standard']))].sort()
        .filter(name => !deleted.has(name)).map(name => path.join(repo, name));
    saveHashes(report('source-sha256.csv'), inputs);
    saveHashes(report('build-sha256.csv'), [path.join(defaultCache, 'build.ninja'), toolchain]);

    const cases = selected.length ? selected : [
        'wow_dialog_getset_fixture', 'wow_dialog_creator_lifetime_fixture',
        'wow_dialog_lifetime_fixture', 'wow_default_messages_fixture', 'wow_default_state_fixture', 'wow_dialog_call_fixture',
        'wow_edit_call_fixture', 'wow_edit_memory_callbacks_fixture', 'wow_control_brush_fixture',
        'wow_default_window_binding_fixture', 'wow_default_native_fixture', 'wow_dialog_context_fixture',
        'wow_dialog_creation_entry_fixture', 'wow_dialog_finalization_fixture', 'wow_dialog_end_original_fixture',
        'wow_dialog_keyboard_entry_fixture', 'wow_dialog_mnemonic_lifetime_fixture', 'wow_dialog_keyboard_lifetime_fixture',
        'wow_control_string_fixture', 'wow_text_measure_failure_fixture', 'wow_mnemonic_drawing_fixture', 'wow_default_original_fixture',
        'wow_button_drawing_fixture', 'wow_control_draw_state_fixture', 'wow_dialog_navigation_fixture',
        'wow_edit_view_fixture', 'wow_button_focus_service_probe', 'wow_dialog_native_owner_probe',
        'wow_control_fnid_fixture', 'wow_native_controls_fixture', 'wow_dialog_initialization_fixture', 'wow_dialog_template_fixture',
        'wow_task_profile_fixture', 'wow_task_profile_existing_fixture', 'wow_edit_allocation_fixture', 'wow_edit_conversion_fixture',
        'wow_def_window_bits_fixture', 'wow_original_dde_free_fixture'
    ];
    const env = { ...process.env, MVDM_OBSERVER_PRIVATE_DESKTOP: '1' };
    for (const name of cases) {
        const binary = path.join(defaultCache, 'bin', name + '.exe');
        const observed = await runOwned(binary, [], {
            env, cwd: defaultCache, stdout: report(name + '.stdout.log'), stderr: report(name + '.stderr.log'), timeout: 30000,
            onSpawn: pid => console.log(name + ' PID=' + pid + ' timeout_seconds=30')
        });
        if (name === 'wow_button_focus_service_probe' && observed.exit === 0)
            assert.match(fs.readFileSync(report(name + '.stdout.log'), 'utf8'), /^private_desktop=1$/m);
        results.push({ name, pid: observed.pid, exit: observed.exit, started: observed.started, sha256: hashFile(binary) });
        console.log(name + ' exit=' + observed.exit);
    }
    exit = Number(results.some(row => row.exit !== 0));
} finally {
    fs.writeFileSync(report('exit.txt'), String(exit) + '\n');
    writeJson(report('result.json'), { exit, cases: results });
}
process.exitCode = exit;
