import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { setTimeout as delay } from 'node:timers/promises';
import { fileURLToPath } from 'node:url';
import { buildOwnedPath, fixtureOptions, repo, runOwned, writeJson } from '../../test/observation/fixture-process.mjs';
import { verifiedGuestCommandBanner } from '../../test/observation/guest-archive.mjs';
import { assertNoConflictingPackageBroker, packageBinaryRoot, retirePhysicalRuntimeUsers,
    runtimePackageUsers, verifiedPackageManifest, withPhysicalRuntimeStage } from '../../test/observation/runtime-package.mjs';
import { assertTypeaheadWitness } from '../../test/observation/typeahead-witness.mjs';
import { mergeConsoleTextSnapshots } from './Merge-ConsoleTextSnapshots.mjs';

const readText = file => fs.readFileSync(file, 'utf8').replace(/^\uFEFF/, '');
const mem = 'bytes total conventional memory';
const dosVer = 'MS-DOS Version';
const nativeVer = 'Microsoft Windows [Version';
const resolutionFailure = 'is not recognized as an internal or external command';
const exitSevenBytes = Buffer.concat([Buffer.from('ba0c01b409cd21b8074ccd21', 'hex'), Buffer.from('S10_GUEST_SEVEN$')]);
const fixtures = {
    'STREAM.CMD': '@echo off\r\necho S10_STDOUT\r\necho S10_STDERR 1>&2\r\n',
    'EOF.CMD': '@echo off\r\necho S10_EOF\r\nmore <nul\r\nexit /b 37\r\n',
    'D7.CMD': '@echo off\r\necho S10_DIRECT_SEVEN\r\nexit /b 7\r\n',
};

function commandCases(root, banner) {
    const test = file => path.join(root, 'tests', file);
    const invokeNative = file => ['COMMAND.COM', '/c', 'cmd', '/c', test(file)];
    return [
        { name: 'empty', text: 'exit\r', code: 0, markers: [banner], count: 1 },
        { name: 'native-zero', text: 'ver\rexit\r', code: 0, markers: [nativeVer] },
        { name: 'missing', text: 'missing\rver\rexit\r', code: 0, markers: [resolutionFailure, nativeVer], expectedGuestError: true },
        { name: 'native-seven', args: invokeNative('D7.CMD'), code: 0, markers: ['S10_DIRECT_SEVEN'] },
        { name: 'native-streams', args: invokeNative('STREAM.CMD'), code: 0, markers: ['S10_STDOUT', 'S10_STDERR'] },
        { name: 'native-eof', args: invokeNative('EOF.CMD'), code: 0, markers: ['S10_EOF'] },
        { name: 'mem', text: 'mem\rexit\r', code: 1, markers: [mem] },
        { name: 'nested-empty', text: 'command\rexit\rexit\r', lineDelay: 1000, code: 1, markers: [banner], count: 2 },
        { name: 'nested-mem', text: 'command\rcommand\rmem\rexit\rmem\rexit\rmem\rexit\r', lineDelay: 1000,
            code: 1, markers: [mem], memLines: [3, 5, 7] },
        { name: 'mem-repeat', text: 'mem\rmem\rexit\r', code: 1, markers: [mem], memLines: [1, 2] },
        { name: 'direct-mem', args: ['MEM.EXE'], code: 0, markers: [mem] },
        { name: 'command-c', args: ['COMMAND.COM', '/c', 'ver'], code: 0, markers: [dosVer] },
        { name: 'command-c-seven', args: invokeNative('D7.CMD'), code: 0, markers: ['S10_DIRECT_SEVEN'] },
        { name: 'guest-seven', args: [test('G7.COM')], code: 7, markers: ['S10_GUEST_SEVEN'] },
        { name: 'command-c-mem', args: ['COMMAND.COM', '/c', 'MEM.EXE'], code: 0, markers: [mem] },
        { name: 'direct-seven', args: ['cmd.exe', '/c', test('D7.CMD')], code: 7, markers: ['S10_DIRECT_SEVEN'] },
        { name: 'edit', edit: true, code: 1, markers: [mem] },
        { name: 'nested-mem-typeahead', supplemental: true, text: 'command\rcommand\rmem\rexit\rmem\rexit\rmem\rexit\r',
            lineDelay: 0, code: 1, markers: [mem], witnesses: ['mem', 'mem', 'mem'], witnessLines: [3, 5, 7] },
        { name: 'dos-native-typeahead', supplemental: true, text: 'cmd.exe /d\rrun16 mem\rexit\rmem\rexit\r',
            lineDelay: 0, code: 1, markers: [mem, nativeVer], witnesses: ['run16 mem', 'mem'], witnessLines: [2, 4],
            independentFrontend: true },

    ];
}

const stripRows = text => text.replace(/^\[\d+\]\s?/gm, '').replace(/\s/g, '');
const markerKey = marker => marker.replace(/\s/g, '');
function checkConsole(caseData, report, window) {
    const actualPath = report + '.console.txt';
    let screen = readText(actualPath);
    if (caseData.text && !caseData.memLines && !caseData.witnesses && window) {
        const folder = path.dirname(report);
        const prefix = path.basename(report) + '.line-';
        const snapshots = fs.readdirSync(folder).filter(name => name.startsWith(prefix) && name.endsWith('.console.txt')).sort();
        assert(snapshots.length, 'Missing Window command snapshots: ' + caseData.name);
        screen = mergeConsoleTextSnapshots([...snapshots.map(name => readText(path.join(folder, name))), screen]);
        fs.writeFileSync(report + '.transcript.txt', screen, { flag: 'wx' });
    }
    if (caseData.witnesses) {
        const before = readText(report + '.pre-input-console.txt.console.txt');
        const count = [...caseData.text.matchAll(/\r/g)].length;
        const pages = Array.from({ length: count }, (_, index) => ({
            line: index + 1, text: readText(report + '.line-' + String(index + 1).padStart(2, '0') + '.console.txt'),
        }));
        pages.push({ line: count + 1, text: screen });
        writeJson(report + '.execution.json', assertTypeaheadWitness(before, pages, caseData.witnesses, caseData.witnessLines));
        screen += pages.map(page => page.text).join('\n');
    }
    const plain = stripRows(screen);
    assert(caseData.expectedGuestError ||
        !/(badcommandorfilename|isnotrecognizedasaninternalorexternalcommand)/i.test(plain),
    'Unexpected command-resolution failure: ' + caseData.name);
    for (const marker of caseData.markers) {
        assert(plain.toLowerCase().includes(markerKey(marker).toLowerCase()), 'Missing Console marker: ' + caseData.name + ' ' + marker);
    }
    for (const line of caseData.memLines ?? []) {
        const step = stripRows(readText(report + '.line-' + String(line).padStart(2, '0') + '.console.txt')).toLowerCase();
        const command = step.lastIndexOf('>mem');
        assert(command >= 0 && step.indexOf(markerKey(mem), command) >= 0, 'MEM output not attributed to its own command: ' + line);
    }
    if (caseData.count) assert.equal(plain.split(markerKey(caseData.markers[0])).length - 1, caseData.count, 'Unexpected marker count');
    if (caseData.name === 'native-streams') {
        for (const marker of caseData.markers) assert.equal(screen.split(marker).length, 2, 'Duplicate or missing native stream marker');
    }
}

function checkResult(caseData, report, window, timeout) {
    const fields = Object.fromEntries(readText(report).split(/\r?\n/).flatMap(line => {
        const match = /^([a-z][a-z0-9-]*)=(.*)$/.exec(line);
        return match ? [[match[1], match[2]]] : [];
    }));
    const input = fields['scripted-console-input'] || 'unreported';
    assert(/^\d+$/.test(fields.pid), 'Missing test launcher identity: ' + report);
    if (fields.result === 'timeout') {
        throw new Error('Observation timed out for ' + caseData.name + ' after ' + (fields['timeout-ms'] ?? timeout) +
            ' ms (scripted input: ' + input + '). Report: ' + report);
    }
    assert.equal(fields.result, 'exited', 'Expected actual launcher exit: ' + report);
    assert(/^0x[0-9a-f]{1,8}$/i.test(fields.exit), 'Missing or invalid launcher exit code: ' + report);
    const actual = Number(fields.exit);
    assert.equal(actual, caseData.code, 'Wrong exit: ' + caseData.name);
    if (caseData.text || caseData.edit) assert.equal(input, 'delivered', 'Input was not delivered: ' + caseData.name);
    if (caseData.witnesses) assert.match(readText(report), /milestone-waits=0/, 'Typeahead must use continuous input');
    checkConsole(caseData, report, window);
    return actual;
}

function guestProbe(file) {
    assert(file, 'Guest-seven requires a verified build-root fixture');
    const input = fs.realpathSync(file);
    const delta = path.relative(fs.realpathSync(path.join(repo, 'build')), input);
    assert(delta && !path.isAbsolute(delta) && !delta.split(path.sep).includes('..'), 'Guest fixture must stay below build');
    const image = fs.readFileSync(input);
    assert(image.equals(exitSevenBytes), 'Guest fixture does not contain the expected exit-seven witness');
    return image;
}

async function runCaseObserver(observer, args, options, root, binary, report, captureFrontend) {
    if (!captureFrontend) return runOwned(observer, args, options);
    const abort = new AbortController();
    const parentImage = path.join(binary, 'ntcon.exe').toLowerCase();
    const frontends = new Set();
    let done = false;
    const watching = runOwned(observer, args, { ...options, signal: abort.signal })
        .then(result => ({ result }), error => ({ error })).finally(() => { done = true; });
    try {
        // The physical package was unused at launch and only this observer
        // submits work to it. Retain each independent frontend seen on that
        // exact image path while the guest/native/DOS chain is live.
        while (!done) {
            for (const line of runtimePackageUsers(observer, root).split(/\r?\n/)) {
                const [pid, image] = line.split('\t');
                if (image?.toLowerCase() === parentImage) frontends.add(Number(pid));
            }
            if (!done) await Promise.race([watching, delay(100)]);
        }
        const { result, error } = await watching;
        if (error) throw error;
        const found = [...frontends];
        writeJson(report + '.frontend-pids.json', found);
        const launcher = Number(/^pid=(\d+)\r?$/m.exec(readText(report))?.[1]);
        assert(found.length === 1 && found[0] !== launcher, 'Expected one observed independent frontend');
        return result;
    } finally {
        if (!done) abort.abort(new Error('Frontend observation ended'));
        await watching;
    }
}

export async function verifyCommandExitStatus({ Observer, PackageRoot, ProcessPackageRoot, LogRoot, LogPrefix,
    Cases, GuestFixturePath, ObservationTimeoutMs = '20000', XpGuestMedia = '0', env = process.env }) {
    assert.match(LogPrefix, /^[a-z0-9-]+$/i, 'Invalid report prefix');
    const timeout = Number(ObservationTimeoutMs);
    assert(Number.isInteger(timeout) && timeout >= 1000 && timeout <= 60000, 'Invalid observation timeout');
    assert(['0', '1'].includes(XpGuestMedia), 'XpGuestMedia requires 0 or 1');
    const observer = fs.realpathSync(Observer);
    const launch = fs.realpathSync(PackageRoot);
    const source = fs.realpathSync(ProcessPackageRoot ?? launch);
    const binary = packageBinaryRoot(source);
    for (const name of ['run16.exe', 'ntsrv.exe', 'ntcon.exe', 'ntvdm.exe', 'ntvwm.exe']) {
        const file = path.join(binary, name);
        if (name !== 'ntvwm.exe' || fs.existsSync(file)) {
            assert(fs.readFileSync(file).equals(fs.readFileSync(path.join(packageBinaryRoot(launch), name))), 'Process package differs: ' + name);
        }
    }
    const prefix = buildOwnedPath(path.join(LogRoot, LogPrefix));
    const selection = Cases?.split(',');
    const window = Boolean(env.MVDM_OBSERVER_WINDOW_INPUT);
    const ownedConsole = window && env.MVDM_OBSERVER_PRIVATE_DESKTOP !== '1';
    if (ownedConsole) {
        assert(env.MVDM_OBSERVER_CAF_OWNED_CONSOLE === '1' &&
            env.MVDM_OBSERVER_CAF_OUTER_COMMAND === '"' + path.join(binary, 'run16.exe') + '"',
        'Window input requires the exact launcher of an explicitly owned Console');
    }
    const banner = verifiedGuestCommandBanner(path.join(binary, 'COMMAND.COM'), XpGuestMedia === '1');
    const known = commandCases(source, banner).map(entry => entry.name);
    assert(!selection || (new Set(selection).size === selection.length && selection.every(name => known.includes(name))),
        'Unknown or duplicate ordinary command case');
    const hasGuest = !selection || selection.includes('guest-seven');
    const program = hasGuest || GuestFixturePath ? guestProbe(GuestFixturePath) : null;
    const rows = [];
    async function verify(root, stageBinary, receipt) {
        assertNoConflictingPackageBroker(observer, path.join(stageBinary, 'ntsrv.exe'));
        assert.equal(runtimePackageUsers(observer, root), '', 'Package already in use');
        const tests = path.join(root, 'tests');
        fs.mkdirSync(tests, { recursive: true });
        assert.equal(fs.realpathSync(tests).toLowerCase(), tests.toLowerCase(), 'Test directory is linked');
        const generated = [];
        const inputs = { ...fixtures, ...(program ? { 'G7.COM': program } : {}) };
        const selected = commandCases(root, banner).filter(caseData => selection ? selection.includes(caseData.name) : !caseData.supplemental);
        try {
            for (const [file, bytes] of Object.entries(inputs)) {
                const destination = path.join(tests, file);
                fs.writeFileSync(destination, bytes, { flag: 'wx' });
                generated.push(destination);
            }
            for (const caseData of selected) {
                assert.equal(runtimePackageUsers(observer, root), '', 'Package already in use');
                const report = prefix + '-' + caseData.name + '.txt';
                assert(!fs.existsSync(report), 'Use a fresh observation report');
                const args = [path.join(stageBinary, 'run16.exe'), root, report, ...(caseData.args ?? ['COMMAND.COM'])];
                if (caseData.text) {
                    args.push('--observe-console-input-text', caseData.text);
                    if (caseData.lineDelay !== undefined) args.push('--observe-console-line-delay-ms', String(caseData.lineDelay));
                }
                if (caseData.edit) args.push('--observe-console-edit-return');
                args.push('--observation-timeout-ms', String(timeout));
                const childEnv = { ...env, PATH: stageBinary + ';' + path.join(process.env.SystemRoot, 'System32'),
                    MVDM_BASESRV_TRACE_PATH: report + '.broker.log', MVDM_OBSERVER_INITIAL_GEOMETRY: '80,30' };
                delete childEnv.MVDM_TEST_FRAME_REPORT;
                const started = Date.now();
                let observed;
                try {
                    const result = await runCaseObserver(observer, args, { cwd: root, env: childEnv, timeout: Math.max(55000, timeout + 15000),
                        stdout: report + '.observer-out.txt', stderr: report + '.observer-err.txt' },
                    root, stageBinary, report, caseData.independentFrontend);
                    assert.equal(result.exit, 0, 'Observer failed: ' + caseData.name);
                    observed = { Case: caseData.name, Expected: caseData.code, Actual: checkResult(caseData, report, window, timeout),
                        Report: report, BodyMs: Date.now() - started, CleanupMs: 0 };
                    rows.push(observed);
                    console.log('PASS ' + caseData.name + ': ' + observed.Actual);
                } finally {
                    const cleanup = Date.now();
                    if (runtimePackageUsers(observer, root)) retirePhysicalRuntimeUsers(receipt, observer);
                    assert.equal(runtimePackageUsers(observer, root), '', 'Test process remains after cleanup');
                    if (observed) observed.CleanupMs = Date.now() - cleanup;
                }
            }
        } finally {
            for (const file of generated) fs.unlinkSync(file);
        }
    }
    try {
        if (/^O:\\tmp\\n[0-9a-f]{3}$/i.test(source)) {
            const owner = path.join(source, '.ntvdm64-test-stage.json');
            assert(fs.lstatSync(owner).isFile(), 'Require an owned physical runtime');
            verifiedPackageManifest(source);
            await verify(source, binary, { root: source, source: JSON.parse(readText(owner)).source });
        } else {
            assert(!ownedConsole, 'Owned Console input requires its already staged runtime');
            await withPhysicalRuntimeStage(source, observer, (root, stagedBinary) => verify(root, stagedBinary, { root, source }),
                { freshPackageIdentity: true, retireOwnedUsers: true });
        }
    } finally {
        writeJson(prefix + '-summary.json', rows);
    }
    return rows;
}

if (process.argv[1] && path.resolve(process.argv[1]) === fileURLToPath(import.meta.url)) {
    const options = fixtureOptions(['Observer', 'PackageRoot', 'LogRoot', 'LogPrefix'],
        ['ProcessPackageRoot', 'Cases', 'GuestFixturePath', 'ObservationTimeoutMs', 'XpGuestMedia']);
    await verifyCommandExitStatus(options);
}
