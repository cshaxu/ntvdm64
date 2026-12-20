import assert from 'node:assert/strict';
import { spawnSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { buildFixture, fixtureOptions, freshEvidence, hashFile, prepareBuildEnvironments, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { logonEnvironmentVariables } from './observation/logon-environment.mjs';
import { recordInputs, writeObservationCsv } from './observation/performance-evidence.mjs';
import { requirePrivateDesktop, saveRuntimeManifest, verifiedPackageManifest,
    withPhysicalRuntimeStage } from './observation/runtime-package.mjs';

const switches = ['LeaveHookInstalled', 'OleRoundtrip', 'OpticalNoMedia'];
const flags = new Set(), opts = [];
const argv = process.argv.slice(2);
for (let index = 0; index < argv.length; index++) {
    const arg = argv[index];
    const flag = switches.find(name => arg.toLowerCase() === '-' + name.toLowerCase() ||
        arg.toLowerCase() === '--' + name.replace(/([a-z])([A-Z])/g, '$1-$2').toLowerCase());
    if (flag) {
        assert(!flags.has(flag), 'Duplicate switch: ' + flag);
        flags.add(flag);
    } else opts.push(arg, argv[++index]);
}
const { PackageRoot, Observer, BuildRoot, Case = 'hook', ClipboardFormat, DebugObserver, ProviderBuildRoot,
    OpticalDrive = '5', ExpectedOpticalFrames = '0', Node = process.execPath } = fixtureOptions(
    ['PackageRoot', 'Observer', 'BuildRoot'], ['Case', 'ClipboardFormat', 'DebugObserver', 'ProviderBuildRoot',
        'OpticalDrive', 'ExpectedOpticalFrames', 'CompilerEnvironment', 'Node'], opts);
const kind = Case.toLowerCase(), clip = Number(ClipboardFormat ?? 15), drive = Number(OpticalDrive);
const frames = Number(ExpectedOpticalFrames);
const leave = flags.has('LeaveHookInstalled'), ole = flags.has('OleRoundtrip'), noMedia = flags.has('OpticalNoMedia');
const cases = {
    shell: ['SHLPROBE.EXE', 'win16_shell_probe.asm'],
    hook: ['CBTPROB.EXE', 'win16_hook_probe.asm'],
    word: ['WORDPROB.EXE', 'win16_window_word_probe.asm'],
    caret: ['CARETPRB.EXE', 'win16_caret_probe.asm'],
    clipreject: ['CLIPREJ1.EXE', 'win16_clipreject_probe.asm'],
    keyboard: ['KEYPROBE.EXE', 'win16_keyboard_probe.asm'],
    vdd: ['S44BOP.COM', 's44_vdd_bop.asm'],
    optical: ['CDPROBE.COM', 'win16_optical_probe.asm']
};
assert(Object.hasOwn(cases, kind) || ['media', 'dosaudio', 'ole-descriptors'].includes(kind), 'Unknown case: ' + kind);
assert([15, 3, 131, 49153, 49154].includes(clip), 'Unknown Clipboard format');
assert(Number.isInteger(drive) && drive >= 0 && drive <= 25 && Number.isInteger(frames) && frames >= 0 && frames <= 0xffffffff,
    'Invalid optical drive/frame count');
assert(!leave || kind === 'hook', 'LeaveHookInstalled requires hook case');
assert(!ole || (kind === 'clipreject' && [49153, 49154].includes(clip)), 'OLE roundtrip requires descriptor clipreject');
// One invocation owns fixed compiler inputs. Keep a fresh guest for each case.
const built = new Set();
if (kind === 'ole-descriptors') {
    assert(ProviderBuildRoot && ClipboardFormat === undefined, 'Descriptor matrix owns both clipboard formats');
    const batch = freshEvidence('BuildRoot', ['--build-root', BuildRoot]);
    for (const format of [49153, 49154]) {
        for (const roundtrip of [false, true]) {
            const name = 'ole-' + format + (roundtrip ? '-roundtrip' : '-reject');
            await run('clipreject', format, roundtrip, path.join(batch, name));
        }
    }
} else if (['media', 'dosaudio'].includes(kind)) {
    const args = [path.join(repo, 'test/integration/verify-guest-audio-output.mjs'), '--package-root', PackageRoot,
        '--observer', Observer, '--build-root', BuildRoot, '--case', kind];
    if (DebugObserver) args.push('--debug-observer', DebugObserver);
    const result = spawnSync(Node, args, { stdio: 'inherit', windowsHide: true });
    if (result.error) throw result.error;
    assert.equal(result.status, 0, 'Guest audio check failed');
} else await run(kind, clip, ole, BuildRoot);

async function run(kind, clip, ole, destination) {
    const observer = fs.realpathSync(Observer), pkg = fs.realpathSync(PackageRoot);
    const root = freshEvidence('BuildRoot', ['--build-root', destination]);
    const out = name => path.join(root, name);
    const fixture = name => path.join(repo, 'test/integration/observation', name);
    const cache = path.join(repo, 'build/.ninja/fixtures-x86/guest-probes/shell');
    const [program, source] = cases[kind];
    const reportName = path.parse(program).name + '.BIN';
    const selected = kind === 'optical' ? 'CDPROBE-' + drive + '.COM' :
        kind === 'clipreject' ? 'CLIPREJ-' + clip + (ole ? '-ole' : '') + '.EXE' :
        leave ? 'CBTPROB-stay.EXE' : program;
    const environment = path.join(repo, 'build/.ninja/fixtures-x64/logon-environment.exe');
    const own = (label, file, args, timeout, env) => runOwned(file, args, {
        timeout, env, stdout: out(label + '.out'), stderr: out(label + '.err'),
        onSpawn: pid => writeJson(out(label + '.process.json'), {
            pid, start: new Date().toISOString(), arguments: args, timeoutSeconds: timeout / 1000
        })
    });
    const compile = async (label, arch, ...targets) => {
        const key = JSON.stringify([arch, ...targets]);
        if (built.has(key)) return;
        const result = await buildFixture([arch, ...targets], { stdout: out(label + '.out'), stderr: out(label + '.err') });
        fs.writeFileSync(out(label + '.exit'), result.exit + '\n');
        assert.equal(result.exit, 0, label + ' failed');
        built.add(key);
    };
    const copy = (from, to) => fs.copyFileSync(from, to, fs.constants.COPYFILE_EXCL);
    const capture = (dir, from, to) => {
        if (fs.existsSync(path.join(dir, from))) copy(path.join(dir, from), out(to));
    };
    requirePrivateDesktop(observer, out('environment.txt'));
    try {
        const token = await own('token', 'whoami.exe', ['/groups', '/fo', 'csv', '/nh'], 15000);
        const integrity = /\bS-1-16-\d+\b/.exec(fs.readFileSync(out('token.out'), 'utf8'))?.[0];
        assert(token.exit === 0 && integrity === 'S-1-16-8192', 'Require desktop-capable medium token');
        const runner = fileURLToPath(import.meta.url);
        writeJson(out('runner-context.json'), { pid: process.pid, host: process.execPath, integrity, script_sha256: hashFile(runner) });
        if (!built.size) await prepareBuildEnvironments(['x86', 'x64']);
        await compile('assemble', 'x86', 'win16-shell-probes');
        await compile('environment-build', 'x64', 'logon-environment');
        const nasm = await own('assembler', 'where.exe', ['nasm.exe'], 10000);
        assert.equal(nasm.exit, 0, 'NASM path unavailable');
        const assembler = fs.readFileSync(out('assembler.out'), 'utf8').split(/\r?\n/)[0];
        copy(path.join(cache, selected), out(program));
        recordInputs(out('inputs.csv'), [fixture(source), runner, observer, assembler, out(program), environment, fixture('logon-environment.mjs')]);
        const testFiles = [out(program)], nativePeers = [];
        if (kind === 'shell') {
            copy(path.join(cache, 'SHLCHILD.EXE'), out('SHLCHILD.EXE'));
            testFiles.push(out('SHLCHILD.EXE'));
        }
        if (kind === 'vdd') {
            assert(ProviderBuildRoot, 'Controlled VDD requires current provider build root');
            copy(path.join(ProviderBuildRoot, 's44-bop-vdd.dll'), out('s44-bop-vdd.dll'));
            testFiles.push(out('s44-bop-vdd.dll'));
            recordInputs(out('vdd-inputs.csv'), [out('s44-bop-vdd.dll'), path.join(repo, 'test/integration/vdd/s44_test_vdd.c')]);
        }
        if (kind === 'caret') {
            copy(path.join(cache, 'CARHOST.DLL'), out('CARHOST.DLL'));
            nativePeers.push(out('CARHOST.DLL'));
            recordInputs(out('native-inputs.csv'), [fixture('wow_caret_native_observer.c'), out('CARHOST.DLL')]);
        }
        if (ole) {
            assert(ProviderBuildRoot, 'Require exact provider build root');
            const provider = fs.realpathSync(ProviderBuildRoot);
            const map = path.join(provider, 'wow32.dll.map'), image = path.join(provider, 'wow32.dll');
            const entry = verifiedPackageManifest(pkg).find(row => row.name.toLowerCase() === 'wow32.dll');
            assert(entry?.inputSha256.toUpperCase() === hashFile(image), 'Provider build differs from package input');
            const text = fs.readFileSync(map, 'utf8');
            const address = /_wow_ole_convert_descriptor@8\s+([0-9a-f]{8})\s+f\b/i.exec(text)?.[1];
            const base = /Preferred load address is ([0-9a-f]+)/i.exec(text)?.[1];
            const rva = parseInt(address,16) - parseInt(base,16);
            assert(Number.isInteger(rva) && rva >= 0 && rva <= 0xffffffff, 'Invalid product conversion RVA');
            await compile('native-compile', 'x86', 'win16-ole-peer', provider);
            copy(path.join(repo, 'build/.ninja/fixtures-x86-ole/guest-probes/shell/OLEHOST.DLL'), out('OLEHOST.DLL'));
            nativePeers.push(out('OLEHOST.DLL'));
            copy(map, out('provider.map'));
            recordInputs(out('native-inputs.csv'), [fixture('wow_ole_descriptor_roundtrip.c'), out('OLEHOST.DLL'), map, image]);
            writeJson(out('provider-binding.json'), { rva, input_sha256: entry.inputSha256, package_sha256: entry.sha256 });
        }
        const logon = await logonEnvironmentVariables(environment, out('environment-process.json'));
        await withPhysicalRuntimeStage(pkg, observer, async (stage, binary) => {
            saveRuntimeManifest(stage, out('manifest.json'));
            recordInputs(out('runtime-inputs.csv'), fs.readdirSync(binary, { withFileTypes: true })
                .filter(item => item.isFile()).map(item => path.join(binary, item.name)));
            const env = { ...logon, TEMP: stage, TMP: stage, S44_VDD_TRACE_PATH: out('vdd.txt'),
                MVDM_OBSERVER_PRIVATE_DESKTOP: '1', MVDM_WOW_WINDOW_TRACE_PATH: out('windows.txt') };
            writeObservationCsv(out('environment-shape.csv'), Object.entries(env).map(([name, value]) =>
                ({ name, characters: name.length + value.length + 2 })));
            const tests = path.join(stage, 'tests');
            let file = observer, args = [path.join(binary, 'run16.exe'), tests, out('observer.txt'), '--wait',
                path.join(tests, program), '--observation-timeout-ms', '45000'];
            if (DebugObserver) {
                file = fs.realpathSync(DebugObserver);
                recordInputs(out('debugger-inputs.csv'), [file, fixture('wow_exception_observer.c')]);
                args = ['--exe', observer, args.map(arg => '"' + arg + '"').join(' '), out('exceptions.txt')];
            }
            let result;
            try {
                result = await own('observer', file, args, DebugObserver ? 135000 : 55000, env);
            } finally {
                capture(tests, reportName, 'guest-report.bin');
                capture(tests, 'SHLCHILD.BIN', 'child-report.bin');
            }
            fs.writeFileSync(out('observer.exit'), result.exit + '\n');
            assert(!DebugObserver, 'Diagnostic debugger run; inspect exceptions separately');
            const report = fs.readFileSync(out('observer.txt'), 'utf8');
            assert(result.exit === 0 && /^result=exited\r?$/m.test(report) && /^exit=0x00000000\r?$/mi.test(report),
                'Guest launcher did not complete normally');
            const message = verifyReport(out, kind, ole);
            fs.writeFileSync(out('result.txt'), 'PASS ' + message + '\n');
        }, { freshPackageIdentity: true, testFiles, nativePeers, retireOwnedUsers: true });
        fs.writeFileSync(out('exit.txt'), '0\n');
        console.log(fs.readFileSync(out('result.txt'), 'utf8').trim());
    } catch (error) {
        fs.writeFileSync(out('failure.txt'), error.stack + '\n');
        fs.writeFileSync(out('exit.txt'), '1\n');
        throw error;
    }
}

function verifyReport(out, kind, ole) {
    if (kind === 'vdd') {
        const screen = fs.readFileSync(out('observer.txt.console.txt'), 'utf8');
        const trace = fs.readFileSync(out('vdd.txt'), 'utf8').trimEnd().split(/\r?\n/);
        assert(/S44BOP OK/i.test(screen) && !/S44BOP FAIL/i.test(screen), 'Original BOP registration failed');
        for (const marker of ['BOP_INIT', 'BOP_DISPATCH', 'HOOK_INSTALL_OK', 'HOOK_INVALID_OK', 'IO_INSTALL_OK',
            'IO_INB', 'IO_OUTB', 'DETACH', 'HOOK_REMOVE_OK']) assert(trace.includes(marker), 'Missing VDD marker: ' + marker);
        assert(!trace.some(line => /FAIL|UNEXPECTED/i.test(line)), 'Controlled VDD reported failure');
        return 'original BOP registration, dispatch, deregistration, hook management and I/O callbacks';
    }
    const bytes = fs.readFileSync(out('guest-report.bin'));
    const word = offset => bytes.readUInt16LE(offset);
    const list = (count, offset = 4) => Array.from({ length: count }, (_, i) => word(offset + i * 2));
    const slice = (offset, length) => [...bytes.subarray(offset, offset + length)];
    const signature = (text, length) => assert(bytes.length === length && bytes.toString('ascii', 0, 4) === text, 'Invalid ' + text + ' report');
    const save = record => writeJson(out('guest-report.json'), record);
    const fields = (names, offset = 4) => Object.fromEntries(names.split(' ').map((name, i) => [name, word(offset + 2 * i)]));
    if (kind === 'optical') {
        signature('CDP1', 65);
        const record = { ...fields('count first version isCd signature absoluteReadCarry volumeStatus diskStatus readLongStatus repeatStatus'),
            volume: bytes.readUInt32LE(24), repeatVolume: bytes.readUInt32LE(28), diskInfo: slice(32, 7), letters: slice(39, 26) };
        save(record);
        const expected = noMedia ? 0x810c : 0x0100;
        assert(record.count && record.version === 0x215 && record.isCd === 1 && record.signature === 0xadad &&
            record.letters.includes(drive), 'MSCDEX registration/enumeration mismatch');
        assert(record.absoluteReadCarry === 0 && record.readLongStatus === 0x8103, 'Unsupported read contract mismatch');
        assert([record.volumeStatus, record.diskStatus, record.repeatStatus].every(status => status === expected) &&
            record.volume === record.repeatVolume, 'Original optical TOC/volume/repeat failed');
        assert(noMedia ? record.volume === 0 && record.diskInfo.slice(1).every(value => value === 0) : record.volume > 0,
            'Unexpected TOC volume or empty-drive result');
        assert(!frames || record.volume === frames, 'Optical frame count mismatch');
        return noMedia ? 'original empty optical drive enumeration and failed TOC' :
            'original MSCDEX registration, enumeration, TOC and repeated volume query';
    }
    if (kind === 'shell') {
        signature('SHL1', 42);
        const rows = [0, 14, 28].map(offset => {
            assert.equal(bytes.toString('ascii', offset, offset + 4), 'SHL1');
            return fields('phase errors success failure task', offset + 4);
        });
        save(rows);
        assert(rows.every((row, phase) => row.phase === phase && row.errors === 0) &&
            rows[2].success > 32 && rows[2].failure <= 32, 'Shell return and continuation failed');
        const child = fs.readFileSync(out('child-report.bin'));
        assert(child.length === 14 && child.toString('ascii', 0, 4) === 'SHL1' && child.readUInt16LE(4) === 3,
            'Shell child did not finish');
        const parent = rows[0].task, task = child.readUInt16LE(12);
        assert(parent && task && task !== parent && rows.every(row => row.task === parent), 'Shell task identity mismatch');
        return 'actual guest ShellExecute success, failure, child execution and parent continuation';
    }
    if (kind === 'keyboard') {
        signature('KBP1', 144);
        const returns = list(12), edgeReturns = list(5, 108);
        save({ returns, payload: slice(28, 80), edgeReturns, edgePayload: slice(118, 26) });
        for (const offset of [28, 36]) assert.deepEqual(slice(offset, 8), [65, 98, 57, 0, 165, 165, 165, 165]);
        for (const offset of [44, 52]) assert.deepEqual(slice(offset, 8), [65, 0, 90, 57, 165, 165, 165, 165]);
        assert(slice(60, 8).every(byte => byte === 165), 'Zero-count conversion wrote output');
        const nameLength = returns[10];
        assert(returns[6] === 32 && returns.slice(7, 10).every(Boolean) && nameLength >= 1 && nameLength <= 31 &&
            returns[11] === 1, 'Keyboard scalar, name or ToAscii result mismatch');
        assert(bytes[68 + nameLength] === 0 && [100, 101, 106, 107].every(offset => bytes[offset] === 165) &&
            bytes[102] === 32 && returns[5] === returns[8], 'Keyboard name, buffer or Space scan mismatch');
        assert(edgeReturns.every(value => value === 0), 'Invalid query, short name or noncharacter returns mismatch');
        for (const offset of [118, 122, 130, 134]) assert.deepEqual(slice(offset, 4), [0, 165, 165, 165]);
        assert([...slice(126, 4), ...slice(142, 2)].every(byte => byte === 165), 'Edge result guard overwritten');
        return 'real Win16 keyboard conversions, scalar queries, Space and buffer guards';
    }
    if (kind === 'clipreject') {
        signature('CRJ1', 18);
        const values = list(7);
        save(values);
        assert(values[1] === (ole ? 15 : 0) && values[2] === 1 && values[3] === 0 && values.slice(4).every(Boolean),
            'Structured format lost guest ownership or cleanup');
        return ole ? 'actual OLE conversion, invalid input, direction and ownership' :
            'original Win16 clipboard rejection and caller cleanup';
    }
    if (kind === 'caret') {
        signature('CAR1', 24);
        const values = list(10);
        save(values);
        assert(values.slice(0, 6).every(value => value === 1) && values[6] === 7 && values[7] === 9 && values[8] && values[9],
            'Caret ownership, visibility, position or cleanup mismatch');
        return 'original Win16 solid and gray caret, visibility, position, replacement and destruction';
    }
    if (kind === 'word') {
        signature('WWP1', 22);
        const record = fields('created_value previous inside_read readback destroyed unregistered class_extra second_previous second_read');
        save(record);
        assert(record.created_value === 0x5a39 && record.previous === 0 && record.inside_read === 0x5a39 &&
            record.readback === 0x5a39 && record.destroyed && record.unregistered && record.class_extra === 2 &&
            record.second_previous === 0x5a39 && record.second_read === 0x6b4a, 'Window creation or extra-word contract failed');
        return 'original USER16 creation parameter and two-byte window-word persistence';
    }
    signature('CBT1', 600);
    writeJson(out('observed-classes.json'), Array.from({ length: 16 }, (_, index) => {
        const offset = 88 + 32 * index;
        return bytes.toString('ascii', offset, offset + 32).split('\0')[0];
    }));
    const rows = [0, 22, 44, 66].map(offset => {
        assert.equal(bytes.toString('ascii', offset, offset + 4), 'CBT1');
        return fields('phase errors created queried nested vetoed destroyed unhooked freed', offset + 4);
    });
    save(rows);
    assert(rows.every((row, i) => row.phase === [0, 1, 2, 4][i] && row.errors === 0), 'CBT phase/failure mismatch');
    const last = rows[3];
    assert(last.created === 4 && last.queried === 4 && last.nested === 1 && last.vetoed === 1 &&
        last.destroyed === 3 && last.unhooked === Number(!leave) && last.freed === Number(!leave),
        'CBT callback, nesting, veto or cleanup mismatch');
    return leave ? 'real Win16 CBT hook left installed until task exit; hook slot state requires separate witness' :
        'real Win16 CBT query, nested creation, veto, recovery, unhook and launcher completion';
}
