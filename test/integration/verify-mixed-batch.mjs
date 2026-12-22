import assert from 'node:assert/strict';
import { spawnSync } from 'node:child_process';
import { randomUUID } from 'node:crypto';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { setTimeout as delay } from 'node:timers/promises';
import { assertBatchJournal } from '../support/batch-journal.mjs';
import { buildOwnedPath, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { inspectPhysicalRuntimeStage, requirePrivateDesktop, retirePhysicalRuntimeUsers, runtimePackageUsers,
    saveRuntimeManifest, withPhysicalRuntimeStage } from './observation/runtime-package.mjs';
import { withTestEventGroup } from './observation/test-input-event.mjs';

const named = [];
let typeahead = false;
const argv = process.argv.slice(2);
for (let index = 0; index < argv.length; ++index) {
    const option = argv[index].toLowerCase();
    if (option === '--typeahead' || option === '-typeahead') {
        assert(!typeahead, 'Duplicate typeahead switch');
        typeahead = true;
    } else if (/^--?(?:cases|shells|modes)$/.test(option)) {
        const values = [];
        while (argv[index + 1] && !argv[index + 1].startsWith('-')) values.push(argv[++index]);
        named.push(option, values.join(','));
    } else named.push(option, argv[++index]);
}
const input = fixtureOptions(['RuntimeRoot', 'Observer', 'Probe32', 'Probe64', 'GuestFixture', 'LogRoot'],
    ['Gui32', 'Gui64', 'PifBuilder', 'WindowObserver', 'Cases', 'Shells', 'Modes'], named);
function selection(text, allowed, fallback = allowed) {
    const selected = text === undefined ? fallback : text.split(',').map(value => allowed.find(item =>
        item.toLowerCase() === value.toLowerCase()));
    assert(selected.every(Boolean) && new Set(selected).size === selected.length, 'Invalid or duplicate matrix selection');
    return selected;
}
const cases = selection(input.Cases, ['Mixed', 'Search', 'Native', 'Wow'], ['Mixed']);
const shells = selection(input.Shells, ['COMMAND', 'CMD32', 'CMD64']);
const modes = selection(input.Modes, ['Console', 'Window']);
const source = fs.realpathSync(input.RuntimeRoot);
buildOwnedPath(source);
const observer = fs.realpathSync(input.Observer);
const evidence = freshEvidence('LogRoot', ['--log-root', input.LogRoot]);
const out = name => path.join(evidence, name);
const read = file => fs.readFileSync(file, 'utf8');
const tools = path.join(repo, 'test/integration/observation');
const reader = input.WindowObserver && fs.realpathSync(input.WindowObserver);
const pif = input.PifBuilder ?? path.join(repo, 'assets/release/PIF.EXE');
assert(!cases.includes('Wow') || reader, 'WOW BAT needs actual private-desktop window observation');
requirePrivateDesktop(observer, out('environment.txt'));

function machine(file) {
    const pe = fs.readFileSync(file);
    return pe.readUInt16LE(pe.readUInt32LE(60) + 4);
}
assert.equal(machine(input.Probe32), 0x14c);
assert.equal(machine(input.Probe64), 0x8664);
if (cases.includes('Native')) {
    assert(input.Gui32 && input.Gui64, 'Native requires both GUI probe widths');
    assert.equal(machine(input.Gui32), 0x14c);
    assert.equal(machine(input.Gui64), 0x8664);
}
const templates = Object.fromEntries(['mixed_batch.bat', 'mixed_batch_child.bat', 'mixed_batch_native.bat',
    'mixed_batch_search.bat', 'mixed_batch_wow.bat'].map(name => [name,
    read(path.join(repo, 'test/integration/mixed-batch', name))]));
writeJson(out('inputs.json'), { ObserverHash: hashFile(observer), Probe32Hash: hashFile(input.Probe32),
    Probe64Hash: hashFile(input.Probe64), GuestHash: hashFile(input.GuestFixture), Typeahead: typeahead, Templates: templates });
writeJson(out('harness.json'), { RunnerHash: hashFile(fileURLToPath(import.meta.url)),
    CheckerHash: hashFile(fileURLToPath(new URL('../support/batch-journal.mjs', import.meta.url))),
    Gui32Hash: input.Gui32 ? hashFile(input.Gui32) : null, Gui64Hash: input.Gui64 ? hashFile(input.Gui64) : null,
    PifBuilderHash: cases.includes('Search') ? hashFile(pif) : null });

function expectedJournal(kind, id, first, second) {
    const row = step => step + ':' + id;
    const native = (step, bits, arg = '') => row(step) + '|bits=' + bits + '|arg=' + arg + '|hook=1';
    if (kind === 'Search') return [row('SEARCHBEGIN'), row('COMFIRST'), native('CWD64', 64), native('LAUNCH64', 64),
        row('FOUND'), row('BAREBAT'), row('PIF7'), native('PATH32', 32), row('SEARCHMISSING'), native('FINAL', 64)];
    if (kind === 'Native') return [row('ADVBEGIN'), native('IN32', 32), row('STDIN32'), native('IN64', 64), row('STDIN64'),
        native('GUIWAIT32', 32), row('GUIWAITED32'), native('GUIWAIT64', 64), row('GUIWAITED64'),
        native('GUISTART', 32, first), native('RELEASE', 64, first), 'GEND:' + row('GUISTART'), row('STARTRETURN'),
        native('GUIROOT', 64, second), native('RELEASE2', 32, second), 'GEND:' + row('GUIROOT'), row('GUIROOTRETURN'),
        native('GUIEXPLICIT', 32), row('GUIEXPLICIT37'), row('MISSINGFAILED'), native('FINAL', 64)];
    if (kind === 'Wow') return [row('WOWBEGIN'), row('WOWSTARTED'), native('FINAL', 64)];
    return [row('BEGIN'), row('DOS7'), native('N32', 32, 'two words'), row('RC32'), row('CHILD'), native('CHILD64', 64),
        row('CHILD64RC'), row('CHILDDOS7'), native('CHILD32', 32), native('RETURN64', 64), row('CHILDEND'),
        row('CALLRETURN'), row('DOSAGAIN'), native('N64', 64), row('RC64'), row('DONE')];
}
const minesWindow = /^window=\S+ class=Minesweeper visible=1 text=Minesweeper\r?$|^window-utf16=\S+ visible=1 class=(626B96F7|00C900A800C000D7|004D0069006E00650073007700650065007000650072) text=\1\r?$/m;
const results = [];
try {
    await withPhysicalRuntimeStage(source, observer, async (runtime, binary) => {
        const stage = inspectPhysicalRuntimeStage(runtime);
        const launcher = path.join(binary, 'run16.exe');
        saveRuntimeManifest(runtime, out('stage-manifest.json'));
        const fixture = path.join(runtime, 'tests/S7');
        fs.mkdirSync(fixture, { recursive: true });
        const authored = { 'P32.EXE': input.Probe32, 'P64.EXE': input.Probe64, 'G7.COM': input.GuestFixture, 'PICK.EXE': input.Probe32 };
        if (cases.includes('Native')) Object.assign(authored, { 'G32.EXE': input.Gui32, 'G64.EXE': input.Gui64 });
        for (const [name, file] of Object.entries(authored)) fs.copyFileSync(file, path.join(fixture, name));
        const identity = ['run16.exe', 'ntsrv.exe', 'ntcon.exe', 'ntvdm.exe', 'ntvwm.exe', 'ntmon.exe',
            'WOW32.DLL', 'VDMREDIR.DLL', 'nthook32.dll', 'nthook64.dll'].map(Name => ({
                Name, Sha256: hashFile(path.join(binary, Name))
            }));
        writeJson(out('package.json'), identity);
        const windir = process.env.SystemRoot;
        const baseEnv = Object.fromEntries(Object.entries(process.env).filter(([name]) => !/^(?:MVDM_OBSERVER_|PATH$)/i.test(name)));
        Object.assign(baseEnv, { PATH: binary + ';' + path.join(windir, 'System32'), MVDM_OBSERVER_PRIVATE_DESKTOP: '1',
            MVDM_OBSERVER_SHORT_HISTORY: '1', MVDM_OBSERVER_OWN_JOB: '1' });

        for (const mode of modes) for (const shell of shells) for (const kind of cases) {
            if (kind === 'Native' && shell === 'COMMAND') continue; // START belongs to native CMD.
            const run = async (event, event2) => {
                const id = randomUUID().slice(0, 8);
                const label = [shell, mode, kind].join('-');
                const caseId = label + '-' + id;
                const dir = path.join(fixture, 'case' + results.length);
                fs.mkdirSync(dir);
                const file = name => path.join(dir, name);
                const member = name => path.join(fixture, name);
                const trace = file('TRACE.TXT');
                const guest = member('G7.COM');
                const report = out(label + '.txt');
                const values = { CASE: caseId, TRACE: trace, DOS: guest, N32: member('P32.EXE'), N64: member('P64.EXE'),
                    N32OUT: file('N32.OUT'), N32ERR: file('N32.ERR'), CHILD: file('CHILD.BAT'), FIXTURE: fixture, BINARY: binary,
                    WINMINE: path.join(runtime, 'WINMINE.EXE'), GUI32: member('G32.EXE'), GUI64: member('G64.EXE'),
                    EVENT: event, EVENT2: event2, INPUT: file('INPUT.TXT'), RUN16: launcher, MISSING: file('NOMISS.EXE'),
                    DIR: dir, PIF: file('G7.PIF') };
                const started = Date.now();
                let passed = false;
                try {
                    if (kind === 'Search') {
                        fs.copyFileSync(input.GuestFixture, file('DUAL.COM'));
                        fs.copyFileSync(input.Probe32, file('DUAL.EXE'));
                        fs.copyFileSync(input.Probe64, file('PICK.EXE'));
                        fs.writeFileSync(file('FIND.BAT'), '@echo off\r\necho FOUND:' + caseId + '>>' + trace + '\r\n', 'ascii');
                        fs.copyFileSync(path.join(tools, 'fixtures/standard-profile.pif'), values.PIF);
                        const updated = await runOwned(pif, ['update', values.PIF, '--program', guest, '--close-on-exit'], {
                            stdout: out(label + '-pif.log'), timeout: 10000
                        });
                        assert.equal(updated.exit, 0, 'PIF generation failed');
                    }
                    for (const [template, target] of [[kind === 'Mixed' ? 'mixed_batch.bat' : 'mixed_batch_' + kind.toLowerCase() + '.bat', 'MAIN.BAT'],
                        ['mixed_batch_child.bat', 'CHILD.BAT']]) {
                        const content = templates[template].replace(/@([A-Z0-9]+)@/g, (full, name) => {
                            assert(Object.hasOwn(values, name), 'Unknown template token: ' + full);
                            return values[name];
                        });
                        fs.writeFileSync(file(target), content.replace(/\r?\n/g, '\r\n'), 'ascii');
                    }
                    const native = shell !== 'COMMAND';
                    const command = path.join(windir, shell === 'CMD64' ? 'System32' : 'SysWOW64', 'cmd.exe');
                    if (native) assert.equal(machine(command), shell === 'CMD64' ? 0x8664 : 0x14c, 'Real CMD image machine mismatch');
                    const target = native && shell === 'CMD64' && machine(launcher) === 0x14c
                        ? path.join(windir, 'Sysnative/cmd.exe') : native ? command : path.join(binary, 'COMMAND.COM');
                    const env = { ...baseEnv, MVDM_OBSERVER_POST_EXIT_MS: kind === 'Wow' ? '5000' : '0' };
                    if (!typeahead) env.MVDM_OBSERVER_MILESTONE_INPUT = '1';
                    if (mode === 'Window') env.MVDM_OBSERVER_WINDOW_INPUT = '1';
                    const args = [launcher, binary, report, target, ...(native ? ['/d'] : []),
                        '--observe-console-input-text', file('MAIN.BAT') + '\rexit\r', '--observation-timeout-ms', '45000'];
                    if (typeahead) args.push('--observe-console-line-delay-ms', '0');
                    const controller = new AbortController();
                    let done = false;
                    let observerPid;
                    const observed = runOwned(observer, args, { cwd: binary, env, stdout: report + '.stdout', stderr: report + '.stderr',
                        signal: controller.signal, timeout: 56000, onSpawn: pid => { observerPid = pid; }
                    }).then(receipt => ({ receipt }), error => ({ error })).finally(() => { done = true; });
                    let wowWindows = '';
                    try {
                        if (kind === 'Wow') {
                            const scanDeadline = Date.now() + 45000;
                            while (!done && Date.now() < scanDeadline && !minesWindow.test(wowWindows)) {
                                if (observerPid) for (const [pid, image] of runtimePackageUsers(observer, runtime)
                                    .split(/\r?\n/).map(line => line.split('\t'))) {
                                    if (image?.toLowerCase() !== path.join(binary, 'ntvdm.exe').toLowerCase()) continue;
                                    const snap = spawnSync(reader, [pid, 'NTVDMConsoleTest-' + observerPid], {
                                        windowsHide: true, encoding: 'utf8', timeout: 5000
                                    });
                                    if (snap.error) throw snap.error;
                                    if (snap.status === 0) wowWindows += snap.stdout + '\n';
                                }
                                if (!minesWindow.test(wowWindows)) await delay(100);
                            }
                            fs.writeFileSync(out(label + '-windows.txt'), wowWindows);
                            assert.match(wowWindows, minesWindow, 'The actual Mines UI did not start');
                        }
                        const { receipt, error } = await observed;
                        if (error) throw error;
                        assert.equal(receipt.exit, 0, 'Observer failed: ' + label);
                    } finally {
                        if (!done) controller.abort();
                        await observed;
                    }
                    const result = read(report);
                    assert.match(result, /^result=exited\r?$/m, 'Root shell did not complete');
                    const exit = shell === 'COMMAND' ? kind === 'Wow' ? '00000000' : '00000001' : '00000013';
                    assert.match(result, new RegExp('^exit=0x' + exit + '\\r?$', 'm'), 'Wrong root completion');
                    const expected = expectedJournal(kind, caseId, event, event2);
                    writeJson(out(label + '-expected.json'), expected);
                    const lines = read(trace).replace(/^\uFEFF/, '').split(/\r\n|\n|\r/);
                    if (lines.at(-1) === '') lines.pop();
                    assertBatchJournal(lines, expected);
                    if (kind === 'Mixed' || kind === 'Native') {
                        const step = kind === 'Mixed' ? 'N32' : 'IN32';
                        assert(read(values.N32OUT).includes('S7-NATIVE-32:' + step + ':' + caseId + ':'));
                        assert(read(values.N32ERR).includes('S7-STDERR-32:' + step + ':' + caseId), 'Wrong native stderr');
                    }
                    passed = true;
                    console.log('PASS ' + label + ' exact journal, real widths and exit codes');
                } finally {
                    try {
                        if (fs.existsSync(trace)) fs.copyFileSync(trace, out(label + '-journal.txt'));
                        retirePhysicalRuntimeUsers(stage, observer);
                        fs.rmSync(dir, { recursive: true });
                    } finally {
                        results.push({ Shell: shell, Mode: mode, Kind: kind, RunId: id, Passed: passed,
                            ElapsedMs: Date.now() - started, Fixture: dir });
                    }
                }
            };
            const suffixes = ['R', 'G', 'D'];
            if (kind === 'Native') await withTestEventGroup(observer, suffixes, first =>
                withTestEventGroup(observer, suffixes, second => run(first, second)));
            else await run('', '');
        }
        for (const { Name, Sha256 } of identity) assert.equal(hashFile(path.join(binary, Name)), Sha256, 'Runtime changed: ' + Name);
    }, { retireOwnedUsers: true });
} finally {
    writeJson(out('results.json'), results);
}
