import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildFixture, repo, runOwned } from '../../support/fixture-process.mjs';
import { checkedPath } from '../../support/output-path.mjs';
import { verifyWin31Identity } from './verify-win31-identity-receipts.mjs';

const hostSystem32 = path.join(process.env.SystemRoot, 'System32');
const hostCmd = path.join(hostSystem32, 'cmd.exe');
const nativeCommand = /\s/.test(hostCmd) ? '"' + hostCmd + '"' : hostCmd;
const hostPath = hostSystem32 + ';' + process.env.SystemRoot;
const roles = ['A', 'B'];

export async function bindPairController(o, dest, template, image, extra, reuse) {
    const patch = name => path.join(dest, 'PATCH', name);
    const binder = path.join(repo, 'build/.ninja/fixtures-x64/win31-probe-paths.exe');
    const packageFile = name => path.join(o.PackageRoot, 'system32', name);
    async function own(file, args, label) {
        const result = await runOwned(file, args, { timeout: 30000 });
        assert.equal(result.exit, 0, label + ' failed. ' + result.stdout + result.stderr);
    }
    function pif(name, title, program, directory, mode) {
        return own(path.join(repo, 'assets/release/PIF.EXE'), ['create', patch(name), '--title', title, '--program', patch(program),
            '--directory', directory, '--arguments', '', '--config', '', '--autoexec', '', '--close-on-exit',
            '--w386-flags', mode, '--min-memory', '128', '--max-memory', '640'], 'pif-' + name);
    }
    assert.equal((await buildFixture(['x64', 'win31-probe-paths'], {})).exit, 0,
        'Identity binder build failed');
    const bindPair = async witness => {
        for (const role of roles) {
            let directory = patch('');
            if (o.NativeGuestDirectoryRoot) {
                directory = path.win32.join(o.NativeGuestDirectoryRoot, 'V' + role);
                const hostDirectory = checkedPath(path.join(o.NativeHostDirectoryRoot, 'V' + role));
                assert(fs.readFileSync(path.join(hostDirectory, 'OWN.TXT'), 'utf8') === role &&
                    !fs.existsSync(path.join(hostDirectory, 'CWD.OK')), 'Fresh supplied native cwd witness required');
            } else if (o.DirectoryPair || (o.Continuation && !o.DirectorySnapshotControl)) {
                directory = patch('V' + role);
                fs.mkdirSync(directory);
                if (o.DirectoryPair) fs.writeFileSync(path.join(directory, 'OWN.TXT'), role, { flag: 'wx' });
            }
            const bind = ['--identity', template, patch(role + '.COM'), '@VM_IDENTITY_RESULT@', patch(role + '.BIN'),
                '@VM_PAIR_READY@', patch('PAIR.KEY'), '@VM_ROLE@', role];
            if (o.NestedCommand) bind.push('@VM_NESTED_OUTPUT@', patch(role + '.TXT'));
            if (o.RetireCommand) {
                const ready = patch('NATIVE.OK');
                const line = o.RetireGuestImage ? o.RetireGuestImage + ' ' + ready :
                    nativeCommand + ' /c "echo READY>' + ready + ' & pause"';
                bind.push('@VM_NATIVE_READY@', ready, '@VM_NATIVE_COMMAND@', line + '\r');
            }
            if (o.RealCommand || o.RetireCommand) {
                const commandPath = (o.NestedCommand ? patch('') + ';' : '') + packageFile('') + ';' + hostPath;
                bind.push('--env', 'ROLE=' + role, '--env', 'ROUND=0', '--env', 'PATH=' + commandPath);
                if (o.NativeGuestDirectoryRoot) bind.push('--env', 'CHECK_CWD=1',
                    '--env', 'EXPECTED_CWD=' + path.join(o.NativeHostDirectoryRoot, 'V' + role));
            }
            if (o.OrderedCommandImage || o.UnreadInputImage) {
                const ordered = patch('ORDER.EXE');
                const parameters = ' T479-' + path.basename(dest) + ' ' + o.FirstCommand;
                let command = (o.GuestOrderedImage ?? ordered) + parameters;
                if (o.GuestResumeOrder) {
                    command += ' guest-resume ' + patch('ACK');
                    bind.push('@VM_RESUME_ACK@', patch('ACK-' + role + '.OK'));
                }
                const resizeMode = o.VisibleResizeRoundTrip ? 'visible-roundtrip' : o.VisibleResizeCommand ? 'visible-resize' : 'resize';
                const prefix = ordered + ' T481-' + path.basename(dest) + ' ' + o.FirstCommand;
                if (o.ResizeCommand) command = prefix + ' ' + resizeMode + ' ' + patch('RESIZE');
                if (o.GuestCodepage) command = prefix + ' codepage ' + patch('CODEPAGE');
                if (o.LifecycleAction) command = witness + ' T481 ' + o.FirstCommand + ' hold ' + patch('HOLD');
                if (o.UnreadInputImage) command = patch('UNREAD.EXE') + ' ' + patch('INPUT') + ' ' + o.UnreadInputMode + ' --vm';
                bind.push('@VM_ORDER_COMMAND@', command + '\r');
            }
            if (o.Continuation || o.DirectoryPair) bind.push('@VM_DIRECTORY@', directory);
            await own(binder, bind, 'bind-' + role);
            await pif(role + '.PIF', 'VM identity ' + role, role + '.COM', directory,
                o.FullscreenVmControl ? '0x2100a' : '0x21002');
        }
    };
    if (!o.LifecycleAction) await bindPair();
    const fields = ['@VM_API_PATH@', patch('VMLOAD.BIN'), '@VM_A_PATH@', patch('A.BIN'), '@VM_B_PATH@', patch('B.BIN')];
    if (o.Reuse) {
        if (o.RetireCommand) await own(binder, ['--identity', reuse, patch('REUSE.COM'), '@VM_NATIVE_COMMAND@',
            nativeCommand + ' /c exit 37\r', '--env', 'PATH=' + hostPath], 'bind-reuse');
        await pif('REUSE.PIF', 'VM reuse', 'REUSE.COM', patch(''), '0x21002');
        fields.push('@VM_REUSE_PROGRAM@', patch('REUSE.PIF'), '@VM_REUSE_RESULT@', patch('REUSE.BIN'));
    }
    await own(binder, ['--fields', image, ...fields, ...extra], 'bind-controller');
    return bindPair;
}

// Real production continuations retire before the editor VMs start.
export async function prepareEditorGrid({pkg, dest, win, task, patch}) {
    const options = { PackageRoot: pkg, ProductionNative: true, RealCommand: true, Continuation: true,
        VisibleResizeRoundTrip: true, ResizeCommand: true, OrderedCommandImage: true, FirstCommand: 'A' };
    const image = path.join(win, 'VMGRID.EXE');
    fs.copyFileSync(path.join(repo, 'assets/test/host/ORDER.EXE'), patch('ORDER.EXE'), fs.constants.COPYFILE_EXCL);
    fs.copyFileSync(path.join(repo, 'assets/test/win16/GRID31.EXE'), image, fs.constants.COPYFILE_EXCL);
    await bindPairController(options, dest, path.join(repo, 'assets/test/dos/IDEDIT.COM'), image, [
        '@W31_BOOT_PATH@', patch('IGBOOT.BIN'), '@W31_READY_PATH@', patch('IGREADY.BIN'),
        '@VM_AUDIO@', path.join(dest, 'PLAY31.EXE'), '@VM_RESIZE_A@', patch('A.PIF'), '@VM_RESIZE_B@', patch('B.PIF')]);
    return () => verifyWin31Identity({ ...options, InstallRoot: dest, OutputRoot: task, ChainEditors: true,
        DriverImage: path.join(win, 'SYSTEM', 'MLTITASK.386') });
}
