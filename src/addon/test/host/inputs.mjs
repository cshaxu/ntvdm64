// Explicit maintenance only. No fixture graph builds these standalone programs.
import { execFileSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';
import { workRoot } from '../../../../tools/build/TempPolicy.mjs';

import { messageInputs } from './message-inputs.mjs';

export const inputs = {
    ...messageInputs,
    'host/console-prepend-native.exe': ['console_prepend_native_test.c','x86','/MT'],
    'host/frontend-capability-inheritance.exe': ['frontend_capability_inheritance_test.c','x86','/MT','user32.lib'],
    'host/wow-console-native.exe': ['wow_console_native_test.c','x86','/MT','user32.lib'],
    'host/console-handoff-pty.exe': ['console_handoff_pty_probe.c','x64','/MT','user32.lib'],
    'host/unpaired-cui.exe': ['run16_unpaired_native_test.c','x86','/MT','/link','/subsystem:console'],
    'host/unpaired-gui.exe': ['run16_unpaired_native_test.c','x86','/MT','/link','/subsystem:windows','/entry:wmainCRTStartup'],
    'host/HOSTPAIR.EXE': ['native-pair.c', 'x86', '/MT', '/W4', '/WX', '/O2'],
    'host/HOLD.EXE': ['retire-hold.c', 'x86', '/MT', '/W4', '/WX', '/O2'],
    'host/search-native.exe': ['search-native.c', 'x86', '/MT', '/W4', '/WX', '/O2'],
    'host/path-boundary-probe.exe': ['path-boundary-probe.c', 'x86', '/MT', '/W4', '/O2', 'winmm.lib'],
    'host/audio-output-observer.exe': ['audio_output_observer.c', 'x64', '/MT',
        'ole32.lib', 'uuid.lib', 'winmm.lib', 'mmdevapi.lib'],
    'host/console-live-snapshot.exe': ['console_live_snapshot.c', 'x64', '/MT', '/std:c11', 'user32.lib'],
    'host/worker-window-snapshot.exe': ['worker_window_snapshot.c', 'x64', '/MT', '/TC',
        '/W4', '/std:c11', '/WX', '/wd4201', '/D_CRT_SECURE_NO_WARNINGS', '/link', 'user32.lib', 'dbghelp.lib'],
    'host/ORDER.EXE': ['ordered-command.c', 'x86', '/MT', '/W4', '/WX', '/O2'],
    'host/native-host-root-probe.exe': ['native_host_root_probe.c', 'x64', '/MT',
        '/link', '/subsystem:console', '/entry:wmainCRTStartup'],
    'host/frontend-gui-boundary-test.exe': ['frontend_gui_boundary_test.c', 'x86', '/MT',
        '/link', '/subsystem:windows', 'kernel32.lib'],
    'host/LFNCMP95.EXE': ['win32-files.c', 'x86', '/TC', '/Od', '/Oi', '/GS-', '/Zl',
        '/arch:IA32', '/D_WIN32_WINNT=0x0400', '/DWINVER=0x0400', '/W4', '/WX',
        '/link', '/nodefaultlib', '/entry:mainCRTStartup', '/subsystem:windows',
        '/osversion:4.0', '/machine:x86', '/dynamicbase:no', '/nxcompat:no', '/safeseh:no',
        '/stack:0x100000,0x1000', 'kernel32.lib', 'user32.lib', 'advapi32.lib', 'shell32.lib',
        'ole32.lib', 'uuid.lib']
};
for (const arch of ['x86', 'x64']) {
    const dir = 'host/' + arch + '/';
    inputs[dir + 'PROOF.EXE'] = ['pe-return.c', arch, '/MT', '/W4', '/WX', '/O2',
        '/link', '/subsystem:windows', '/entry:mainCRTStartup', '/stub:receipt.exe'];
    inputs[dir + 'application-search-identity.exe'] = ['application_search_identity_probe.c',arch,
        '/MT','/link','/subsystem:windows','/entry:wWinMainCRTStartup'];
    inputs[dir + 'native-vt-producer.exe'] = ['native_vt_producer.c', arch, '/MT', '/O2', '/W4',
        '/we4013', '/std:c11', '/DWIN32_LEAN_AND_MEAN'];
    inputs[dir + 'mixed-batch-cui.exe'] = ['mixed_batch_probe.c', arch, '/MT', '/W4', '/we4013',
        '/we4311', '/we4302', '/DUNICODE', '/D_UNICODE', '/link', '/subsystem:console', '/entry:wmainCRTStartup'];
}

export function refreshNative(name) {
    const [source, arch, ...flags] = inputs[name];
    const repo = path.resolve(import.meta.dirname, '../../../..');
    const output = path.join(repo, 'assets/test', name);
    fs.mkdirSync(path.dirname(output), {recursive:true});
    const vs = process.env.NTVDM_VSDEVCMD ||
        'C:\\Program Files (x86)\\Microsoft Visual Studio\\2022\\BuildTools\\Common7\\Tools\\VsDevCmd.bat';
    const temp = path.join(workRoot, 'current');
    fs.mkdirSync(temp, {recursive:true});
    const cwd = fs.mkdtempSync(path.join(temp, 'pe-'));
    const image = path.basename(output);
    const command = 'call "' + path.join(repo, 'tools/build/msvc.cmd') + '" ' + arch + ' "' + vs + '" && ' +
        'cl /nologo /Fe' + image + ' "' + path.join(import.meta.dirname, source) + '" ' + flags.join(' ') +
        (name === 'host/LFNCMP95.EXE' ? ' && editbin /nologo /subsystem:windows,4.0 ' + image :
            (flags.includes('/link') ? '' : ' /link') + ' /manifest:embed');
    try {
        if (flags.includes('/stub:receipt.exe'))
            execFileSync('nasm', ['-f','bin', '-DMARK=' + (arch === 'x86' ? 88 : 89),
                '-o','receipt.exe',path.join(import.meta.dirname,'pe-return.asm')], {cwd, windowsHide:true});
        execFileSync(process.env.ComSpec, ['/d', '/v:off', '/s', '/c', '"' + command + '"'], {
            cwd, windowsHide: true, windowsVerbatimArguments: true, stdio: 'inherit',
            env: {...process.env, TMP: temp, TEMP: temp, TMPDIR: temp, VSCMD_SKIP_SENDTELEMETRY:'1'}
        });
        fs.copyFileSync(path.join(cwd, image), output);
    } finally {
        fs.rmSync(cwd, {recursive: true});
    }
}
