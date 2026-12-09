import assert from 'node:assert/strict';
import { spawnSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { buildFixture, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { readObservationCsv, recordInputs } from './observation/performance-evidence.mjs';
import { requirePrivateDesktop, saveRuntimeManifest, verifiedPackageManifest,
    withPhysicalRuntimeStage } from './observation/runtime-package.mjs';

const switches = new Set();
const args = process.argv.slice(2).filter(argument => {
    const flag = argument.toLowerCase().replace(/-/g, '');
    if (!['sharedclipboard', 'callbackreturnonly', 'ownertaskexit', 'clipboarddib'].includes(flag) ||
        !argument.startsWith('-')) return true;
    assert(!switches.has(flag), 'Duplicate option: ' + argument);
    switches.add(flag);
    return false;
});
const shared = switches.has('sharedclipboard');
const callbackReturn = switches.has('callbackreturnonly');
const ownerExit = switches.has('ownertaskexit');
const dib = switches.has('clipboarddib');
const { PackageRoot, Observer, BuildRoot, FrozenInputsRoot } =
    fixtureOptions(['PackageRoot', 'Observer', 'BuildRoot'], ['FrozenInputsRoot', 'CompilerDriver', 'Nasm'], args);
assert(!(callbackReturn && ownerExit), 'Select one Clipboard lifetime witness');
assert(!(FrozenInputsRoot && ownerExit), 'Task-exit witness requires its freshly assembled inputs');

const out = freshEvidence('BuildRoot', ['--build-root', path.resolve(repo, BuildRoot)]);
const at = name => path.join(out, name);
const observer = fs.realpathSync(Observer);
const packageRoot = fs.realpathSync(PackageRoot);
const assembly = path.join(repo, 'test/integration/observation/win16_clipboard_probe.asm');
const bridge = path.join(repo, 'test/integration/observation/wow_clipboard_native_bridge.c');
const probe = at('CLIPPRB.EXE');
const peer = at('GENHOST.DLL');
const retirement = at('CLIPRET.EXE');
const kind = ownerExit ? 'exit' : callbackReturn ? 'return' : 'normal';

try {
    if (shared) {
        const result = spawnSync(observer, ['--environment-check', '6', at('environment.txt')],
            { windowsHide: true, timeout: 10000 });
        if (result.error) throw result.error;
        assert.notEqual(result.status, 42, 'ENVIRONMENT_BLOCKED [input-desktop, clipboard]: ' + at('environment.txt'));
        assert.equal(result.status, 0, 'Shared Clipboard environment check failed');
    } else {
        requirePrivateDesktop(observer, at('environment.txt'));
    }
    const manifest = verifiedPackageManifest(packageRoot);
    await prepareInputs();
    recordInputs(at('inputs.csv'), [fileURLToPath(import.meta.url), assembly, bridge, probe, peer,
        observer, path.join(packageRoot, 'product-system32-manifest.json'),
        ...manifest.map(image => path.join(packageRoot, 'system32', image.name)), ...(ownerExit ? [retirement] : [])]);
    await withPhysicalRuntimeStage(packageRoot, observer, observe, {
        topLevelNames: ['system32', 'system', 'system.ini', 'product-system32-manifest.json'],
        testFiles: [probe], nativePeers: [peer], retireOwnedUsers: true
    });
} catch (error) {
    fs.writeFileSync(at('failure.txt'), (error.stack ?? String(error)) + '\n');
    throw error;
}

async function prepareInputs() {
    const copy = (from, to) => fs.copyFileSync(from, to, fs.constants.COPYFILE_EXCL);
    if (FrozenInputsRoot) {
        const frozen = fs.realpathSync(FrozenInputsRoot);
        const inputs = readObservationCsv(path.join(frozen, 'inputs.csv'));
        const files = ['CLIPPRB.EXE', 'GENHOST.DLL'].map(name => path.join(frozen, name));
        for (const file of [assembly, bridge, ...files]) {
            const rows = inputs.filter(row => path.resolve(row.Path).toLowerCase() === file.toLowerCase());
            assert(rows.length === 1 && rows[0].Hash.toUpperCase() === hashFile(file),
                'Frozen Clipboard input does not match seal: ' + file);
        }
        copy(files[0], probe);
        copy(files[1], peer);
        fs.writeFileSync(at('frozen-inputs.txt'), 'PASS reused immutable checked Clipboard probe and native bridge\n');
        return;
    }
    const built = await buildFixture(['x86', 'wow-clipboard-probes'], {
        stdout: at('build.txt'), stderr: at('build.stderr.txt')
    });
    writeJson(at('producer.json'), built);
    assert.equal(built.exit, 0, 'Clipboard fixture build failed');
    const cache = path.join(repo, 'build/.ninja/fixtures-x86/guest-probes/clipboard');
    const variant = path.join(cache, kind + '-' + Number(dib));
    copy(path.join(variant, 'CLIPPRB.EXE'), probe);
    copy(path.join(variant, 'clipprobe.lst'), at('clipprobe.lst'));
    copy(path.join(cache, 'native-' + Number(dib), 'GENHOST.DLL'), peer);
    if (ownerExit) copy(path.join(cache, 'CLIPRET.EXE'), retirement);
}

async function observe(runtime, binary) {
    saveRuntimeManifest(runtime, at('manifest.json'));
    const env = Object.fromEntries(Object.entries(process.env).filter(([key]) =>
        !/^(?:PATH|TEMP|TMP|MVDM_OBSERVER_PRIVATE_DESKTOP)$/i.test(key)));
    Object.assign(env, {
        TEMP: runtime, TMP: runtime, PATH: binary + ';' + path.join(process.env.SystemRoot, 'System32'),
        MVDM_WOW_WINDOW_TRACE_PATH: at('window-trace.txt'),
        MVDM_WOW_CALLBACK_SCOPE_TRACE_PATH: at('callback-scope-trace.txt'),
        MVDM_WOW_CALLBACK_CPU_TRACE_PATH: at('callback-cpu-trace.txt'),
        MVDM_WOW_DISPATCH_TRACE_PATH: at('dispatch-trace.txt'),
        MVDM_WOW_CLIPBOARD_BRIDGE_TRACE_PATH: at('native-bridge-trace.txt')
    });
    if (!shared) env.MVDM_OBSERVER_PRIVATE_DESKTOP = '1';
    const cwd = path.join(runtime, 'tests');
    const arguments_ = [path.join(binary, 'run16.exe'), cwd, at('observer.txt'), '--wait',
        path.join(cwd, 'CLIPPRB.EXE'), '--observation-timeout-ms', '10000'];
    let receipt;
    try {
        receipt = await runOwned(observer, arguments_, {
            stdout: at('observer.stdout'), env, timeout: 15000,
            onSpawn: pid => writeJson(at('observer-process.json'), { pid, arguments: arguments_, deadlineSeconds: 15 })
        });
        fs.writeFileSync(at('observer-exit.txt'), String(receipt.exit) + '\n');
    } finally {
        const reports = fs.readdirSync(runtime, { recursive: true, withFileTypes: true })
            .filter(entry => entry.isFile() && entry.name.toUpperCase() === 'CLIPPRB.BIN');
        if (reports.length === 1) {
            fs.copyFileSync(path.join(reports[0].parentPath, reports[0].name), at('guest-report.bin'), fs.constants.COPYFILE_EXCL);
        }
    }
    assert.equal(receipt.exit, 0, 'Clipboard observer failed');
    const report = fs.readFileSync(at('observer.txt'), 'utf8').split(/\r?\n/);
    assert(report.includes('result=exited') && report.includes('exit=0x00000000'),
        'Clipboard guest/launcher did not complete normally');
    assert(fs.existsSync(at('guest-report.bin')), 'Clipboard probe did not emit one report inside its owned stage');
    const rows = parseReport();
    const final = rows.at(-1);
    const trace = fs.readFileSync(at('window-trace.txt'), 'utf8');
    if (ownerExit) {
        assert(!/WindowDispatch .*message=0306 /.test(trace) && /TaskRetirement .*stage=complete status=0/.test(trace),
            'Task rundown called the departing Clipboard owner or did not finish');
        const created = [...trace.matchAll(/WindowCreate .*result=([0-9a-f]{8}) .*claimed=1 /gi)]
            .filter(match => (parseInt(match[1], 16) & 0xffff) === final.nativeHandle);
        assert.equal(created.length, 1, 'Expected exactly one owned native window');
        assert.equal((await runOwned(retirement, [created[0][1]], {
            stdout: at('retirement.txt'), timeout: 15000
        })).exit, 0, 'Native Clipboard owner/window retirement failed');
    } else {
        assert.match(trace, /^.*WindowDispatch .*message=0306 .*result=447A0000 /m,
            'Original callback did not return through the original guest procedure');
    }
    for (const input of readObservationCsv(at('inputs.csv'))) {
        assert.equal(hashFile(input.Path), input.Hash, 'Input changed: ' + input.Path);
    }
    const transfers = Number(!callbackReturn && !ownerExit);
    const mode = ownerExit ? 'task-exit' : callbackReturn ? 'callback-return' : 'transfer';
    const result = [
        'WOW_CLIPBOARD_TRANSFER_OK', 'mode=' + mode, 'format=' + (dib ? 'CF_DIB' : 'CF_TEXT'),
        'render_handoff=' + (dib ? 'yield' : 'direct'), 'checkpoints=' + rows.length,
        'guest_to_native=' + transfers, 'native_to_guest=' + transfers, 'rejected=' + transfers,
        'deferred=1', 'replacement=' + transfers, 'owner_destroy_renderall=' + Number(!ownerExit),
        'task_exit=' + Number(ownerExit), 'desktop=' + (shared ? 'shared' : 'private')
    ].join(' ');
    fs.writeFileSync(at('result.txt'), result + '\n');
    console.log(result);
}

function parseReport() {
    const expected = ownerExit ? [12, 8, 9, 10, 11, 1, 20]
        : callbackReturn ? [12, 8, 9, 10, 11, 1, 13, 14, 15, 16, 17, 18, 19]
        : [12, 8, 9, 10, 11, 1, 2, 3, 4, 5, 6, 7, 13, 14, 15, 16, 17, 18];
    const bytes = fs.readFileSync(at('guest-report.bin'));
    assert.equal(bytes.length, expected.length * 12, 'Unexpected Clipboard report size');
    const rows = expected.map((_, index) => {
        const offset = index * 12;
        assert.equal(bytes.toString('ascii', offset, offset + 4), 'CLP1', 'Bad Clipboard report signature');
        return {
            phase: bytes.readUInt16LE(offset + 4), errors: bytes.readUInt16LE(offset + 6),
            guestHandle: bytes.readUInt16LE(offset + 8), nativeHandle: bytes.readUInt16LE(offset + 10)
        };
    });
    writeJson(at('guest-report.json'), rows);
    assert.deepEqual(rows.map(row => row.phase), expected, 'Clipboard checkpoints out of order');
    assert(rows.every(row => row.errors === 0), 'Original Clipboard guest/native transfer contract incomplete');
    if (ownerExit) assert(rows.at(-1).nativeHandle, 'Task-exit witness did not report a native handle');
    else if (callbackReturn) assert(rows.at(-1).guestHandle, 'Callback-return witness did not report a guest handle');
    else assert(rows[8].guestHandle && rows[9].guestHandle && rows[9].nativeHandle === 0,
        'Transfer or rejection did not report the expected handles');
    return rows;
}
