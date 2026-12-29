import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { pathToFileURL } from 'node:url';
import { buildFixture, fixtureOptions, hashFile, repo, runOwned, writeJson } from '../../support/fixture-process.mjs';
import { checkedPath } from '../../support/output-path.mjs';
import { prepareGuestProbeCopy, removeGuestProbeCopy } from '../prepare-guest-probe-copy.mjs';
import { runGuestCommand, runPreparedWindowsDesktop } from '../run-prepared-windows-desktop.mjs';
import { buildVmIdentity } from './build-vm-identity.mjs';
import { verifyWin31Identity } from './verify-win31-identity-receipts.mjs';
import { watchWin31Lifecycle } from './win31-lifecycle-watch.mjs';

const switches = ['ExplicitVmd', 'RetireCommand', 'ServiceLoss', 'ConsoleClose', 'Keyboard', 'BlockedKeyboard',
    'ConsumeKeyboard', 'Reuse', 'InitializationFailure', 'Continuation', 'RealCommand', 'ProductionNative', 'NestedCommand',
    'NestedMapMissing', 'NestedMapDirect', 'ReentrantCommand', 'NestedRedirect', 'FillApplication', 'DirectImageOnly',
    'GuestResumeOrder', 'ResizeCommand', 'VisibleResizeCommand', 'VisibleResizeRoundTrip', 'GuestGridControl',
    'GuestCustomFont', 'GuestGridSwitch', 'GuestScanlineControl', 'TraceContinuation', 'VideoApplication',
    'VideoDistinctFonts', 'VideoShortFont', 'VideoFontControl', 'VideoFontEarlyControl', 'VideoFontDirectControl',
    'VideoFontLinearControl', 'FullscreenVmControl', 'DeferredContinuation', 'DirectoryYield', 'DirectoryNetCds',
    'DirectorySnapshotControl', 'LocalDirectoryControl', 'DirectoryPair'];
const required = ['DriverImage', 'PackageRoot', 'InstallSource', 'Observer', 'OutputRoot'];
const values = ['InstallRoot', 'RetirementDriver', 'InstanceDriver', 'MouseDriver', 'RetireGuestImage', 'WorkerCloseMonitor',
    'RegistrySnapshotMonitor', 'RegistrySnapshotMarker', 'InterruptObserver', 'ReuseMapRoot', 'ProductionComspecImage',
    'NestedMapImage', 'NestedMapRoot', 'OrderedCommandImage', 'GuestOrderedImage', 'NativeGuestDirectoryRoot',
    'NativeHostDirectoryRoot', 'GuestCodepage', 'RuntimeCase', 'UnreadInputImage', 'UnreadInputMode', 'FirstCommand', 'DosWitnessImage'];
const hostSystem32 = path.join(process.env.SystemRoot, 'System32');
const hostCmd = path.join(hostSystem32, 'cmd.exe');
const nativeCommand = /\s/.test(hostCmd) ? '"' + hostCmd + '"' : hostCmd;
const hostPath = hostSystem32 + ';' + process.env.SystemRoot;
const roles = ['A', 'B'];

function readOptions(argv) {
    const flags = {}, named = [];
    for (let i = 0; i < argv.length; i++) {
        const flag = switches.find(name => ['-' + name.toLowerCase(),
            '--' + name.replace(/[A-Z]/g, (c, index) => (index ? '-' : '') + c.toLowerCase())].includes(argv[i].toLowerCase()));
        if (flag) {
            assert(!flags[flag], 'Duplicate switch: ' + argv[i]);
            flags[flag] = true;
        } else named.push(argv[i], argv[++i]);
    }
    return { ...fixtureOptions(required, values, named), ...flags };
}

function validate(input) {
    assert(!input.LocalDirectoryControl, 'LocalDirectoryControl is disabled because it requires a physical C: witness');
    const o = { ...input };
    o.GuestCodepage = Number(o.GuestCodepage ?? 0);
    o.RuntimeCase = (o.RuntimeCase ?? '386-dosonly0').toLowerCase();
    o.UnreadInputMode = (o.UnreadInputMode ?? 'sequence').toLowerCase();
    o.FirstCommand = (o.FirstCommand ?? 'A').toUpperCase();
    assert([0, 437, 850].includes(o.GuestCodepage), 'Invalid guest code page');
    assert(['386-dosonly0', '386-dosonly1'].includes(o.RuntimeCase), 'Invalid runtime case');
    assert(['sequence', 'repeat', 'function', 'extended', 'oem'].includes(o.UnreadInputMode), 'Invalid unread input mode');
    assert(roles.includes(o.FirstCommand), 'Invalid first native command');
    if (o.ProductionNative || o.ProductionComspecImage) {
        assert(!o.Continuation && !o.RealCommand && !(o.ProductionNative && o.ProductionComspecImage),
            'Production modes select their own continuation');
        if (o.ProductionComspecImage) o.ProductionComspecImage = fs.realpathSync(o.ProductionComspecImage);
        o.Continuation = o.RealCommand = true;
    }
    if (o.VisibleResizeRoundTrip) o.VisibleResizeCommand = true;
    if (o.VisibleResizeCommand) o.ResizeCommand = true;
    const lifecycle = Boolean(o.ServiceLoss || o.WorkerCloseMonitor);
    assert(!o.GuestGridSwitch || o.GuestGridControl, 'Grid switching requires guest grid control');
    assert(!o.GuestCustomFont || o.GuestGridControl, 'Custom font requires guest grid control');
    assert(!o.GuestCodepage || (o.OrderedCommandImage && o.RealCommand && !o.ResizeCommand && !o.GuestGridControl && !lifecycle),
        'Codepage witness requires independent real ordered commands');
    assert(!o.GuestScanlineControl || o.GuestGridSwitch, 'Scanline control requires guest grid switching');
    assert(!o.GuestGridControl || (o.RealCommand && o.OrderedCommandImage && !o.ResizeCommand && !o.NestedCommand),
        'Guest grid control requires independent real ordered commands');
    assert.equal(Boolean(o.RegistrySnapshotMonitor), Boolean(o.RegistrySnapshotMarker), 'Registry snapshot requires monitor and marker');
    assert(!o.ResizeCommand || (o.OrderedCommandImage && o.RealCommand && !lifecycle), 'Resize requires independent real ordered commands');
    assert(!o.ConsoleClose || o.WorkerCloseMonitor, 'Console close requires management monitor');
    assert(!(o.ServiceLoss && o.WorkerCloseMonitor), 'Select service loss or managed worker close');
    assert(!lifecycle || (o.OrderedCommandImage && o.RealCommand), 'Termination requires real ordered native tasks');
    if (lifecycle) o.LifecycleAction = o.ServiceLoss ? 'serviceLoss' : o.ConsoleClose ? 'consoleClose' : 'workerClose';
    assert(!o.UnreadInputImage || (o.RealCommand && !o.OrderedCommandImage && !o.NestedCommand), 'Unread input requires separate RealCommand witness');
    assert(!o.FillApplication || (o.Continuation && !o.RealCommand), 'Fill application requires diagnostic Continuation');
    assert(!o.NestedRedirect || o.ReentrantCommand, 'Nested redirection requires reentrant commands');
    assert(!o.ReentrantCommand || o.NestedCommand, 'Reentrant command witness requires NestedCommand');
    assert(!o.NestedCommand || o.RealCommand, 'Nested command witness requires RealCommand');
    assert(!o.NestedMapMissing || o.NestedMapImage, 'Missing mapped input control requires NestedMapImage');
    assert(!o.NestedMapDirect || o.NestedMapImage, 'Direct nested execution requires NestedMapImage');
    if (o.NestedMapImage || o.NestedMapRoot) {
        assert(o.NestedCommand && o.NestedMapImage && o.NestedMapRoot && !o.ReentrantCommand && !o.NestedRedirect && !o.ProductionNative,
            'Nested mapping requires the separate diagnostic NestedCommand witness');
        assert.equal(fs.readFileSync(path.join(o.NestedMapRoot, 'NESTED.TXT'), 'utf8'), 'NESTED-MAP', 'Supplied mapped input missing');
        for (const name of ['NESTED.TXT', 'NESTA.OK', 'NESTB.OK']) assert(!fs.existsSync('C:\\' + name), 'Host C control must be absent: ' + name);
        for (const name of ['NESTA.OK', 'NESTB.OK']) assert(!fs.existsSync(path.join(o.NestedMapRoot, name)), 'Fresh nested mapping output required');
    }
    if (o.RealCommand && !o.ProductionNative && !o.ProductionComspecImage) {
        const map = path.join(o.PackageRoot, 'system32/ntvdm.exe.map');
        assert(fs.existsSync(map) && fs.readFileSync(map, 'utf8').includes('mvdm_vm_bridge_bop_direct'),
            'RealCommand requires a staged VM continuation diagnostic worker and link map');
    }
    assert(!o.DirectImageOnly || (o.ProductionNative && o.GuestOrderedImage), 'Direct image requires ProductionNative and explicit guest ordered image');
    assert(!o.GuestResumeOrder || o.DirectImageOnly, 'Guest resume order requires DirectImageOnly');
    if (o.NativeGuestDirectoryRoot || o.NativeHostDirectoryRoot) assert(o.GuestResumeOrder && o.NativeHostDirectoryRoot &&
        /^[A-Za-z]:\\/.test(o.NativeGuestDirectoryRoot ?? ''), 'Native mapped cwd requires guest resume order and explicit guest/host roots');
    assert(!o.GuestOrderedImage || (o.OrderedCommandImage && !o.ResizeCommand && !o.GuestCodepage && !lifecycle &&
        !o.UnreadInputImage && /^[A-Za-z]:\\[^"\r\n]+$/.test(o.GuestOrderedImage)),
        'Guest ordered image requires an explicit drive path and ordinary real ordered commands');
    assert(!o.OrderedCommandImage || o.RealCommand, 'Ordered native commands require RealCommand');
    assert(!o.RetireCommand || (o.RetirementDriver && !o.Continuation && !o.DosWitnessImage), 'Command retirement requires the retirement driver and production witness');
    assert(!o.RetireGuestImage || (o.RetireCommand && !o.Reuse && /^[A-Za-z]:\\[^"\r\n ]+$/.test(o.RetireGuestImage)),
        'Retirement guest image requires ordinary native retirement and explicit drive image');
    assert(!o.RealCommand || (o.Continuation && !o.VideoApplication && !o.Keyboard && !o.DeferredContinuation),
        'Real command witness requires non-deferred Continuation without keyboard/video diagnostics');
    assert(!(o.Reuse && o.RetirementDriver) || o.RetireCommand, 'Combined reuse requires real command retirement');
    if (o.ReuseMapRoot) {
        assert(o.Reuse && !o.RetirementDriver, 'Mapped reuse requires ordinary reuse');
        assert.equal(fs.readFileSync(path.join(o.ReuseMapRoot, 'REUSE.TXT'), 'utf8'), 'REUSE-MAP', 'Missing reuse sentinel');
        assert(!['C:\\REUSE.TXT', 'C:\\REUSE.OK', path.join(o.ReuseMapRoot, 'REUSE.OK')].some(name => fs.existsSync(name)),
            'Fresh mapped reuse control required');
    }
    assert(!o.InitializationFailure || (!o.Reuse && !o.RetirementDriver), 'Initialization failure is a separate witness');
    assert(!o.Continuation || (!o.InitializationFailure && !o.Reuse && !o.RetirementDriver), 'Continuation is a separate witness');
    assert(!o.VideoApplication || o.Continuation, 'VIDEO application requires continuation witness');
    assert(!(o.VideoDistinctFonts || o.VideoShortFont) || (o.VideoApplication && !o.VideoFontControl && !o.VideoFontDirectControl),
        'Distinct/short fonts require the addon VIDEO path');
    assert(!o.VideoFontControl || o.VideoApplication, 'Font control requires VIDEO application');
    assert(!o.VideoFontDirectControl || (o.VideoApplication && !o.VideoFontControl), 'Direct font control requires VIDEO application and excludes BIOS control');
    assert(!o.VideoFontEarlyControl || (o.VideoFontControl || o.VideoFontDirectControl), 'Early font control requires a font control');
    assert(!o.VideoFontLinearControl || o.VideoFontDirectControl, 'Linear font control requires direct font control');
    assert(!o.FullscreenVmControl || o.VideoApplication || o.GuestGridControl, 'Fullscreen control requires VIDEO or guest grid witness');
    assert(!(o.TraceContinuation || o.DeferredContinuation) || o.Continuation, 'Continuation tracing/defer requires its witness');
    assert(!o.DirectorySnapshotControl || (o.Continuation && !o.RealCommand), 'Directory snapshot control requires diagnostic continuation');
    assert(!o.DirectoryYield || (o.Continuation && !o.DeferredContinuation), 'Directory yield control requires immediate continuation');
    assert(!o.Keyboard || (!o.InitializationFailure && !o.Reuse && !o.RetirementDriver && o.InterruptObserver),
        'Keyboard calibration requires an ordinary identity witness and diagnostic interrupt observer');
    assert(!o.BlockedKeyboard || (o.Keyboard && o.DeferredContinuation && o.TraceContinuation),
        'Blocked keyboard requires calibrated input, deferred continuations and tracing');
    assert(!o.ConsumeKeyboard || o.BlockedKeyboard, 'Consumption witness requires blocked keyboard calibration');
    assert(!o.DirectoryPair || !(o.Continuation || o.RetirementDriver || o.DosWitnessImage || o.Keyboard || o.Reuse),
        'DirectoryPair needs the ordinary two-VM identity witness');
    o.PackageRoot = fs.realpathSync(o.PackageRoot);
    o.Observer = fs.realpathSync(o.Observer);
    return o;
}

const dosFlags = {
    DirectoryPair: 'DIRECTORY_PAIR', RetireCommand: 'RETIRE_COMMAND', Continuation: 'CONTINUATION', RealCommand: 'REAL_COMMAND',
    DirectImageOnly: 'DIRECT_IMAGE_ONLY', GuestResumeOrder: 'GUEST_RESUME_ORDER', ProductionComspecImage: 'PRODUCTION_COMSPEC_ONLY',
    GuestGridControl: 'GUEST_GRID_CONTROL', GuestCustomFont: 'GUEST_CUSTOM_FONT', GuestGridSwitch: 'GUEST_GRID_SWITCH',
    GuestScanlineControl: 'GUEST_SCANLINE_CONTROL', NestedCommand: 'NESTED_COMMAND', NestedMapDirect: 'NESTED_MAP_DIRECT',
    NestedMapMissing: 'NESTED_MAP_MISSING', UnreadInputImage: 'UNREAD_INPUT', OrderedCommandImage: 'ORDERED_COMMAND',
    ResizeCommand: 'RESIZED_COMMAND', VisibleResizeCommand: 'VISIBLE_RESIZED_COMMAND', VisibleResizeRoundTrip: 'VISIBLE_RESIZE_ROUNDTRIP',
    DirectoryYield: 'DIRECTORY_YIELD', DirectoryNetCds: 'DIRECTORY_NETCDS', Keyboard: 'KEYBOARD', BlockedKeyboard: 'BLOCKED_KEYBOARD',
    ConsumeKeyboard: 'CONSUME_KEYBOARD', VideoApplication: 'VIDEO_APPLICATION', VideoDistinctFonts: 'VIDEO_DISTINCT_FONTS',
    VideoShortFont: 'VIDEO_SHORT_FONT', VideoFontControl: 'VIDEO_FONT_CONTROL', VideoFontEarlyControl: 'VIDEO_FONT_EARLY_CONTROL',
    VideoFontDirectControl: 'VIDEO_FONT_DIRECT_CONTROL', VideoFontLinearControl: 'VIDEO_FONT_LINEAR_CONTROL'
};
function definitions(options, names) {
    return Object.entries(names).filter(([key]) => options[key]).map(([, name]) => '-D' + name + '=1');
}
function observationEnvironment(o, task) {
    const keep = new Set(['SYSTEMROOT', 'WINDIR', 'COMSPEC', 'PATHEXT', 'SYSTEMDRIVE', 'NUMBER_OF_PROCESSORS',
        'PROCESSOR_ARCHITECTURE', 'PROCESSOR_IDENTIFIER', 'OS', 'PSEXECUTIONPOLICYPREFERENCE']);
    const env = Object.fromEntries(Object.entries(process.env).filter(([key]) => keep.has(key.toUpperCase())));
    if (o.ProductionComspecImage) {
        for (const key of Object.keys(env)) if (key.toUpperCase() === 'COMSPEC') delete env[key];
        env.COMSPEC = o.ProductionComspecImage;
    }
    const flags = {
        RealCommand: 'REAL_COMMAND', NestedCommand: 'NESTED_COMMAND', ReentrantCommand: 'REENTRANT_COMMAND',
        NestedRedirect: 'NESTED_REDIRECT', NestedMapImage: 'NESTED_MAP', NestedMapDirect: 'NESTED_MAP_DIRECT',
        FillApplication: 'FILL_APPLICATION', InterruptObserver: 'INTERRUPT_OBSERVATION', BlockedKeyboard: 'BLOCKED_KEYBOARD',
        ConsumeKeyboard: 'CONSUME_KEYBOARD', VideoApplication: 'VIDEO_APPLICATION', VideoDistinctFonts: 'VIDEO_DISTINCT_FONTS',
        DeferredContinuation: 'CONTINUATION_DEFER', DirectoryNetCds: 'DIRECTORY_NETCDS', DirectorySnapshotControl: 'DIRECTORY_SNAPSHOT',
        DosWitnessImage: 'SCREEN_UNSEEDED'
    };
    for (const [key, name] of Object.entries(flags)) if (o[key]) env['MVDM_' + name] = '1';
    if (o.InitializationFailure) env.MVDM_INIT_FAILURE_REPORT = path.join(task, 'initialization-rollback.bin');
    if (o.TraceContinuation) env.MVDM_CONTINUATION_TRACE = path.join(task, 'continuation-trace.txt');
    return env;
}

async function prepareWitness(o, dest, task, directoryRoot) {
    const patch = name => path.join(dest, 'PATCH', name);
    const out = name => path.join(task, name);
    const binder = path.join(repo, 'build/.ninja/fixtures-x64/win31-probe-paths.exe');
    const packageFile = name => path.join(o.PackageRoot, 'system32', name);
    if(!o.ChainEditors)await runGuestCommand('prepare-win31-matrix', ['launch', dest, task, o.RuntimeCase.endsWith('1') ? '1' : '0', '0',
        o.InitializationFailure ? 'none' : 'pair', o.ExplicitVmd ? '1' : '0'], task, 'prepare-launch.log');
    async function input(file, name) {
        if(o.ChainEditors)return fs.copyFileSync(file,patch(name),fs.constants.COPYFILE_EXCL);
        await runGuestCommand('prepare-test-inputs', ['-GuestPatch', dest, task, fs.realpathSync(file), name], task, 'input-' + name + '.log');
    }
    async function own(file, args, label) {
        const result = await runOwned(file, args, { stdout: out(label + '.log'), stderr: out(label + '.err'), timeout: 30000 });
        assert.equal(result.exit, 0, 'Identity fixture command failed: ' + out(label + '.log'));
    }
    function pif(name, title, program, directory, mode) {
        return own(path.join(repo, 'assets/release/PIF.EXE'), ['create', patch(name), '--title', title, '--program', patch(program),
            '--directory', directory, '--arguments', '', '--config', '', '--autoexec', '', '--close-on-exit',
            '--w386-flags', mode, '--min-memory', '128', '--max-memory', '640'], 'pif-' + name);
    }
    const defines = definitions(o, dosFlags);
    if (o.ChainEditors) defines.push('-DCHAIN_EDITORS=1');
    if (o.ProductionNative || o.ProductionComspecImage) defines.push('-DPRODUCTION_NATIVE_ONLY=1');
    if (o.GuestCodepage) defines.push('-DGUEST_CODEPAGE=' + o.GuestCodepage);
    if (o.UnreadInputImage) defines.push('-DUNREAD_MODE=' + o.UnreadInputMode);
    if (o.DirectoryNetCds) assert.equal(hashFile(packageFile('NTDOS.SYS')),
        '957662320654AD5251C3A8B228A5DADEC28AA65DDDBCBA38C3658A6E7F93BC84', 'Unexpected NTDOS identity');
    if (o.UnreadInputImage) await input(o.UnreadInputImage, 'UNREAD.EXE');
    if (o.OrderedCommandImage && !o.LifecycleAction) await input(o.OrderedCommandImage, 'ORDER.EXE');
    if (o.DosWitnessImage) {
        await runGuestCommand('prepare-test-inputs', [task, fs.realpathSync(o.DosWitnessImage), 'identity.com'], task, 'copy-identity.log');
    } else await buildVmIdentity(out('identity.com'), o.RetirementDriver ? 'retirement' : 'dos', defines);

    assert.equal((await buildFixture(['x64', 'win31-probe-paths'], { stdout: out('identity-paths-build.log') })).exit, 0,
        'Identity binder build failed');
    if (o.NestedCommand) {
        for (const name of ['MEM.EXE', ...(o.ReentrantCommand || o.NestedMapImage ? ['COMMAND.COM'] : [])]) {
            await input(packageFile(name), name);
            assert.equal(hashFile(patch(name)), hashFile(packageFile(name)), 'Nested guest input differs: ' + name);
        }
        if (o.NestedMapImage) await input(o.NestedMapImage, 'NESTCHK.COM');
    }
    const bindPair = async witness => {
        for (const role of roles) {
            let directory = patch('');
            if (o.NativeGuestDirectoryRoot) {
                directory = path.win32.join(o.NativeGuestDirectoryRoot, 'V' + role);
                const hostDirectory = checkedPath(path.join(o.NativeHostDirectoryRoot, 'V' + role));
                assert(fs.readFileSync(path.join(hostDirectory, 'OWN.TXT'), 'utf8') === role &&
                    !fs.existsSync(path.join(hostDirectory, 'CWD.OK')), 'Fresh supplied native cwd witness required');
            } else if (o.DirectoryPair || (o.Continuation && !o.DirectorySnapshotControl)) {
                directory = path.join(directoryRoot, 'V' + role);
                fs.mkdirSync(directory);
                if (o.DirectoryPair) fs.writeFileSync(path.join(directory, 'OWN.TXT'), role, { flag: 'wx' });
            }
            const bind = ['--identity', out('identity.com'), patch(role + '.COM'), '@VM_IDENTITY_RESULT@', patch(role + '.BIN'),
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
    const controller = definitions(o, { InitializationFailure: 'INIT_FAILURE', Reuse: 'REUSE', Keyboard: 'KEYBOARD', BlockedKeyboard: 'BLOCKED_KEYBOARD' });
    const fields = ['@VM_API_PATH@', patch('VMLOAD.BIN'), '@VM_A_PATH@', patch('A.BIN'), '@VM_B_PATH@', patch('B.BIN')];
    if (o.Reuse) {
        await buildVmIdentity(out('reuse.com'), 'reuse', definitions(o, { ReuseMapRoot: 'REUSE_MAP_CHECK', RetireCommand: 'RETIRE_COMMAND' }));
        if (o.RetireCommand) await own(binder, ['--identity', out('reuse.com'), patch('REUSE.COM'), '@VM_NATIVE_COMMAND@',
            nativeCommand + ' /c exit 37\r', '--env', 'PATH=' + hostPath], 'bind-reuse');
        else await input(out('reuse.com'), 'REUSE.COM');
        await pif('REUSE.PIF', 'VM reuse', 'REUSE.COM', patch(''), '0x21002');
        fields.push('@VM_REUSE_PROGRAM@', patch('REUSE.PIF'), '@VM_REUSE_RESULT@', patch('REUSE.BIN'));
    }
    const image=out(o.ChainEditors?'grid.exe':'controller.exe');
    if(o.ChainEditors){
        fs.copyFileSync(path.join(repo,'assets/test/GRID31.EXE'),image,fs.constants.COPYFILE_EXCL);
        fields.push('@W31_BOOT_PATH@',patch('IGBOOT.BIN'),'@W31_READY_PATH@',patch('IGREADY.BIN'));
        fields.push('@VM_AUDIO@',path.join(dest,'PLAY31.EXE'),'@VM_RESIZE_A@',patch('A.PIF'),'@VM_RESIZE_B@',patch('B.PIF'));
    } else await buildVmIdentity(image, 'controller', controller);
    await own(binder, ['--fields', image, ...fields], 'bind-controller');
    return bindPair;
}

// Start two real production continuations before the editor VMs on the
// same private disk. The guest controller waits for their actual retirement.
export async function prepareEditorGrid(PackageRoot,Observer,dest,win,task) {
    const build=await buildFixture(['x86','drive-ordered-command'],{stdout:path.join(task,'order-build.log')});
    assert.equal(build.exit,0,'Native resize witness did not build');
    const o=validate({PackageRoot,Observer,ProductionNative:true,VisibleResizeRoundTrip:true,
        OrderedCommandImage:path.join(process.env.NTVDM_TEMP, 'private-drives/ORDER.exe'),ChainEditors:true});
    const patch=path.join(dest,'PATCH');
    await prepareWitness(o,dest,task,patch);
    fs.copyFileSync(path.join(task,'grid.exe'),path.join(win,'VMGRID.EXE'),fs.constants.COPYFILE_EXCL);
    return ()=>verifyWin31Identity({...o,InstallRoot:dest,OutputRoot:task,
        DriverImage:path.join(win,'SYSTEM','MLTITASK.386'),UnreadInputMode:undefined});
}

export async function runWin31Identity(options) {
    const o = validate(options);
    const copy = await prepareGuestProbeCopy({ ...o, Version: '31' });
    const { Destination: dest, Task: task, Source: source, Original: original } = copy;
    const patch = name => path.join(dest, 'PATCH', name), out = name => path.join(task, name);
    try {
        const directoryRoot = patch('');
        const bindPair = await prepareWitness(o, dest, task, directoryRoot);
        const runtimeWatch = o.LifecycleAction ? watchWin31Lifecycle({
            observer: o.Observer, install: dest, application: fs.realpathSync(o.OrderedCommandImage),
            bindPair, action: o.LifecycleAction
        }) : undefined;
        await runPreparedWindowsDesktop({ PackageRoot: o.PackageRoot, InstallRoot: dest, Observer: o.Observer,
            OutputRoot: out('runtime'), WindowsProbeImage: out('controller.exe'), TimeoutMs: 90000, Case: o.RuntimeCase,
            RegistrySnapshotMonitor: o.RegistrySnapshotMonitor, RegistrySnapshotMarker: o.RegistrySnapshotMarker,
            MatrixMonitor: o.WorkerCloseMonitor ?? o.RegistrySnapshotMonitor, RuntimeWatch: runtimeWatch,
            RetiredNativeCommandMarker: o.RetireCommand ? patch('NATIVE.OK') : undefined,
            ObserverEnvironment: observationEnvironment(o, task) });
        if (!runtimeWatch) verifyWin31Identity({ ...o, InstallRoot: dest, OutputRoot: task, DirectoryRoot: directoryRoot,
            Retirement: Boolean(o.RetirementDriver), ProductionComspec: Boolean(o.ProductionComspecImage),
            UnreadInputMode: o.UnreadInputImage ? o.UnreadInputMode : undefined });
    } finally {
        try {
            if (fs.existsSync(out('runtime'))) for (const name of ['A.BIN', 'B.BIN', 'A.TXT', 'B.TXT',
                'VMLOAD.BIN', 'NATIVE.OK', 'REUSE.BIN']) {
                if (fs.existsSync(patch(name))) fs.copyFileSync(patch(name), out('runtime/' + name));
            }
            const files = fs.readdirSync(source, { recursive: true, withFileTypes: true }).filter(entry => entry.isFile());
            assert.equal(files.length, original.length, 'Original installation file inventory changed');
            for (const row of original) assert.equal(hashFile(source + row.path), row.sha256, 'Original changed: ' + row.path);
            fs.writeFileSync(out('original-unchanged.txt'), 'Original Windows installation bytes verified unchanged\n');
        } finally {
            removeGuestProbeCopy(dest, task, source);
        }
    }
}

if (process.argv[1] && import.meta.url === pathToFileURL(process.argv[1]).href)
    await runWin31Identity(readOptions(process.argv.slice(2)));
