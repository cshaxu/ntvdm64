import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../observation/fixture-process.mjs';
import { verifiedGuestCommandBanner } from '../observation/guest-archive.mjs';
import { packageBinaryRoot, requirePrivateDesktop, saveRuntimeManifest, verifiedPackageManifest,
    withPhysicalRuntimeStage } from '../observation/runtime-package.mjs';

const mouseCases = {
    Mouse: ['MCTEXT.COM', 'CURSOR-TEXT-PASS'],
    Registers: ['CURSOR.COM', 'CURSOR-REGISTERS-PASS'],
    Route: ['MCROUTE.COM', 'CURSOR-ROUTE-PASS'],
};
const { RuntimeRoot, Observer, DiagnosticWorker, ReportRoot, Case = 'Idle', Display = 'Console' } =
    fixtureOptions(['RuntimeRoot', 'Observer', 'DiagnosticWorker', 'ReportRoot'], ['Case', 'Display']);
assert(Case === 'Idle' || Object.hasOwn(mouseCases, Case), 'Unknown frame case');
assert(['Console', 'Window'].includes(Display), 'Unknown display mode');

function buildInput(file) {
    const resolved = fs.realpathSync(file);
    const relative = path.relative(fs.realpathSync(path.join(repo, 'build')), resolved);
    assert(relative && relative !== '..' && !relative.startsWith('..' + path.sep) && !path.isAbsolute(relative),
        'Expected a build-owned input: ' + resolved);
    return resolved;
}

function diagnosticPackage(source, worker, observer, evidence) {
    const [ntvdm] = verifiedPackageManifest(source).filter(row => row.name.toLowerCase() === 'ntvdm.exe');
    const workerHash = hashFile(worker);
    assert(ntvdm.machine === 332 && ntvdm.sha256.toUpperCase() !== workerHash &&
        path.basename(worker).toLowerCase() === 'ntvdm-console-wire-observer.exe', 'Separate x86 wire observer required');
    const diagnostic = path.join(evidence, 'diagnostic');
    fs.cpSync(source, diagnostic, { recursive: true, errorOnExist: true, force: false });
    const target = path.join(packageBinaryRoot(diagnostic), 'ntvdm.exe');
    fs.copyFileSync(worker, target);
    assert.equal(hashFile(target), workerHash);
    const manifest = path.join(diagnostic, 'product-system32-manifest.json');
    const rows = JSON.parse(fs.readFileSync(manifest, 'utf8').replace(/^\uFEFF/, ''));
    const row = rows.find(entry => entry.Name.toLowerCase() === 'ntvdm.exe');
    row.Sha256 = row.InputSha256 = workerHash;
    writeJson(manifest, rows);
    writeJson(path.join(evidence, 'diagnostic.json'), {
        diagnosticOnly: true, source, productWorker: ntvdm.sha256, wireWorker: workerHash, observer: hashFile(observer),
    });
    return diagnostic;
}

function artifactFiles(prefix, extension) {
    const folder = path.dirname(prefix);
    const base = path.basename(prefix) + '-';
    return fs.readdirSync(folder).filter(file => file.startsWith(base) && file.endsWith(extension))
        .map(file => path.join(folder, file));
}

function verifyWindow(report) {
    const caf = fs.readFileSync(report + '.caf.txt', 'utf8');
    assert(/^caf-visible-window=1\b/m.test(caf) && /^result=pass stage=verify-owner error=0\r?$/m.test(caf),
        'Window was not actually observed');
}

function verifyIdle(prefix, screen, elapsed, window, witness) {
    const header = fs.readFileSync(path.join(repo, 'src/compat/include/console_io.h'), 'utf8');
    const version = /^#define CONSOLE_IO_VERSION (\d+)u\s*$/m.exec(header);
    assert(version, 'Missing Console I/O wire version');
    const operations = header.split('enum console_io_operation')[1].split('}')[0].match(/CONSOLE_IO_[A-Z_]+/g);
    const video = operations.indexOf('CONSOLE_IO_VIDEO_BEGIN') + 1;
    assert(video > 0, 'Missing VIDEO_BEGIN ordinal');
    const requests = [];
    for (const file of artifactFiles(prefix, '.log')) {
        const pid = /-(\d+)\.log$/.exec(file)?.[1];
        assert(pid, 'Missing worker PID in wire trace');
        for (const line of fs.readFileSync(file, 'utf8').split(/\r?\n/)) {
            const match = /^(\d+) .* begin .* write requested=\d+ .* error=0 words=((?:[0-9a-f]{8},){7}[0-9a-f]{8})/i.exec(line);
            if (!match) continue;
            const [wire, generation, sequence, operation, , x, y] = match[2].split(',').map(word => parseInt(word, 16));
            if (wire === Number(version[1])) requests.push({ time: Number(match[1]), pid, generation, sequence, operation, x, y });
        }
    }
    assert(requests.length, 'No authenticated worker protocol requests observed');
    const first = requests.reduce((time, request) => Math.min(time, request.time), Infinity);
    const late = request => request.time >= first + 4000 && request.time <= first + 9000;
    const frames = requests.filter(event => event.operation === video && event.x === 1)
        .sort((a, b) => a.time - b.time || a.sequence - b.sequence);
    assert(elapsed >= 11000 && (window ? frames.length : screen.includes(witness)), 'Missing real output or live idle observation');
    const previous = new Map();
    let redundant = 0;
    let changed = 0;
    const mutations = [1, 4, 5, 6, 7, 8, 14, 15, 16, 17, 46];
    for (const frame of frames) {
        const { pid, generation, sequence } = frame;
        const key = pid + ':' + generation;
        const bytes = fs.readFileSync([prefix, pid, generation, sequence].join('-') + '.frame');
        const headerBytes = 1048;
        assert(bytes.length >= headerBytes + 36 && bytes.length === headerBytes + bytes.readUInt32LE(16),
            'Truncated frame snapshot');
        const prior = previous.get(key);
        if (prior && late(frame)) {
            if (!bytes.equals(prior.bytes)) changed++;
            else if (!requests.some(event => event.pid === pid && event.generation === generation &&
                event.sequence > prior.sequence && event.sequence < sequence &&
                ((event.operation === 3 && (event.x !== prior.x || event.y !== prior.y)) ||
                  mutations.includes(event.operation) || (event.operation === video && event.x !== 1)))) redundant++;
        }
        previous.set(key, { bytes, sequence, x: bytes.readInt32LE(headerBytes + 8), y: bytes.readInt32LE(headerBytes + 12) });
    }
    assert.equal(redundant, 0, 'Idle published identical frames without a modifying operation');
    return { totalPublications: frames.length, idleIntervalMs: 5000, changed, redundant, otherRequests: requests.filter(late).length };
}

function verifyMouseFrames(prefix, variant) {
    const sequence = file => Number(/-(\d+)\.frame$/.exec(file)?.[1]);
    const frames = artifactFiles(prefix, '.frame').sort((a, b) => sequence(a) - sequence(b));
    let state = 0;
    let grid;
    for (const file of frames) {
        const bytes = fs.readFileSync(file);
        const cells = 1048 + 16420;
        assert(bytes.length >= cells + 4000 && bytes.readUInt32LE(0) === 80 && bytes.readUInt32LE(8) === 160 &&
            bytes.readUInt32LE(1044) === 1, 'Invalid real text-frame snapshot');
        const first = bytes.readUInt16LE(cells + 1640);
        const second = bytes.readUInt16LE(cells + 1642);
        if (variant === 'Registers') {
            const [col, row, start, height] = [1056, 1060, 1064, 1068].map(offset => bytes.readInt32LE(offset));
            const visible = bytes.readUInt32LE(1080);
            const current = bytes.subarray(cells, cells + 4000);
            const shape = start === 2 && height === 3; // Original VGA cursor height is end-start.
            if (state === 0 && col === 20 && row === 10 && shape && visible === 1) { state = 1; grid = current; }
            else if (state === 1 && col === 20 && row === 10 && visible === 0 && current.equals(grid)) state = 2;
            else if (state === 2 && col === 21 && row === 10 && shape && visible === 1 && current.equals(grid)) state = 3;
        } else if (variant === 'Route') {
            if (state === 0 && first === 0x7020) state = 1;
            else if (state === 1 && first === 0x0720) state = 3;
        } else {
            if (state === 0 && first === 0x7020 && second === 0x0720) state = 1;
            else if (state === 1 && first === 0x0720 && second === 0x7020) state = 2;
            else if (state === 2 && first === 0x0720 && second === 0x0720) state = 3;
        }
    }
    assert.equal(state, 3, 'Actual Window frames missed ordered ' + variant + ' states');
    return { frames: frames.length, orderedStates: state };
}

const out = freshEvidence('ReportRoot', ['--report-root', path.resolve(ReportRoot)]);
const observer = fs.realpathSync(Observer);
requirePrivateDesktop(observer, path.join(out, 'environment.txt'));
const source = buildInput(RuntimeRoot);
const diagnostic = diagnosticPackage(source, buildInput(DiagnosticWorker), observer, out);
const idle = Case === 'Idle';
const idleBanner = idle && verifiedGuestCommandBanner(path.join(packageBinaryRoot(source), 'COMMAND.COM'), true);
const [guest, marker] = mouseCases[Case] ?? [];
const testFiles = idle ? [] : [path.join(repo, 'build/.ninja/fixtures-x86/guest-probes/api', guest)];
if (Case === 'Route') testFiles.push(path.join(repo, 'build/.ninja/fixtures-x64/mouse-tools/mouse-hook.dll'));
const editorFiles = idle ? ['EDIT.COM', 'QBASIC.EXE'].map(name => {
    const source = path.join(repo, 'src/mvdm-guest/dos/v86/cmd/qbasic', name.toLowerCase());
    const target = path.join(out, name);
    fs.copyFileSync(source, target, fs.constants.COPYFILE_EXCL);
    return target;
}) : [];
if (idle) writeJson(path.join(out, 'dos-editor-inputs.json'), editorFiles.map(file => ({ name: path.basename(file), sha256: hashFile(file) })));
const results = [];
for (const variant of idle ? ['command', 'edit'] : [Case]) {
    const editor = idle && variant === 'edit';
    await withPhysicalRuntimeStage(diagnostic, observer, async (stage, binary) => {
        const prefix = path.join(out, variant.toLowerCase());
        saveRuntimeManifest(stage, prefix + '-manifest.json');
        const report = prefix + '.txt';
        const env = Object.fromEntries(Object.entries(process.env).filter(([key]) => !/^(MVDM_OBSERVER_|PATH$)/i.test(key)));
        Object.assign(env, { PATH: binary + ';' + path.join(process.env.SystemRoot, 'System32'),
            MVDM_OBSERVER_PRIVATE_DESKTOP: '1', MVDM_OBSERVER_OWN_JOB: '1', MVDM_TEST_CONSOLE_WIRE_PATH: prefix });
        const window = !idle || Display === 'Window';
        if (window) env.MVDM_OBSERVER_WINDOW_INPUT = '1';
        if (!idle) Object.assign(env, { MVDM_OBSERVER_INITIAL_GEOMETRY: '80,30', MVDM_OBSERVER_TEXT_CURSOR: '1' });
        if (Case === 'Route') Object.assign(env, {
            MVDM_OBSERVER_MOUSE_HOOK: path.join(stage, 'tests', 'mouse-hook.dll'), MVDM_OBSERVER_MOUSE_RETIRE: '1',
        });
        const args = [path.join(binary, 'run16.exe'), stage, report,
            '--observation-timeout-ms', idle ? '12000' : '60000', idle ? 'command' : path.join(stage, 'tests', guest)];
        if (idle && (editor || window)) {
            const editorDirectory = path.join(stage, 'tests');
            if (editor) env.PATH = editorDirectory + ';' + env.PATH;
            const command = editor ? path.join(editorDirectory, 'EDIT.COM') : 'ver';
            args.push('--observe-console-input-text', command + '\r');
        }
        const start = Date.now();
        const result = await runOwned(observer, args, { cwd: stage, env, timeout: idle ? 25000 : 65000,
            stdout: prefix + '.stdout', stderr: prefix + '.stderr' });
        const record = fs.readFileSync(report, 'utf8').split(/\r?\n/);
        const screen = fs.readFileSync(report + '.console.txt', 'utf8');
        assert(result.exit === 0 && record.includes(idle ? 'result=timeout' : 'result=exited') &&
            record.includes(idle ? 'exit=0x53504354' : 'exit=0x00000000'), 'Unexpected guest completion');
        if (window) verifyWindow(report);
        if (!idle) assert(screen.includes(marker), 'Missing guest witness: ' + marker);
        const checks = idle ?
            verifyIdle(prefix, screen, Date.now() - start, window, variant === 'edit' ? 'Welcome to the MS-DOS Editor' : idleBanner) :
            verifyMouseFrames(prefix, variant);
        results.push({ variant, display: window ? 'Window' : 'Console', ...checks });
        console.log('PASS ' + variant + ' ' + (window ? 'Window' : 'Console') + ' frame publication');
    }, { freshPackageIdentity: true, testFiles: editor ? editorFiles : testFiles, retireOwnedUsers: true });
}
writeJson(path.join(out, 'result.json'), results);
