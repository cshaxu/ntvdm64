import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildFixture, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { withPhysicalRuntimeStage } from './observation/runtime-package.mjs';
import { verifyPrintOutput } from './observation/print-witness.mjs';

const cases = {
    'raw-spool': { image: 'RAWPROBE', source: 'win16_raw_spool_probe.asm', normalExit: false },
    dc: { image: 'DCPROBE', source: 'win16_dc_probe.asm' },
    dialog: { image: 'DLGPROBE', source: 'win16_dialog_probe.asm', trace: true },
    'common-dialog': { image: 'CDLPROBE', source: 'win16_common_dialog_probe.asm', trace: true },
    print: { image: 'PRNPROBE', source: 'win16_print_probe.asm', normalExit: false }
};
const { Case, PackageRoot, Observer, BuildRoot, DebugObserver } = fixtureOptions(
    ['Case', 'PackageRoot', 'Observer', 'BuildRoot'], ['DebugObserver', 'Nasm']);
const name = Case.toLowerCase();
assert(Object.hasOwn(cases, name), 'Invalid Win16 guest contract: ' + Case);
const { image, source, trace, normalExit = true } = cases[name];
assert(!DebugObserver || trace, 'DebugObserver is valid for the dialog cases');
const observer = fs.realpathSync(Observer);
const debuggerImage = DebugObserver ? fs.realpathSync(DebugObserver) : null;
const root = freshEvidence('BuildRoot', ['--build-root', BuildRoot]);
const file = leaf => path.join(root, leaf);
const sourcePath = path.join(repo, 'test/integration/observation', source);

async function prepare() {
    if (name === 'print') {
        const build = await buildFixture(['x86', 'win16-print', root], {
            stdout: file('assemble.txt'), stderr: file('assemble.stderr.txt'),
            onSpawn: pid => writeJson(file('producer.json'), { pid, start: new Date().toISOString(), case: name })
        });
        assert.equal(build.exit, 0, 'Win16 print probe assembly failed');
        const cache = path.join(repo, 'build/.ninja/fixtures-x86/guest-probes/win16');
        fs.copyFileSync(path.join(cache, image + '.lst'), file('probe.lst'), fs.constants.COPYFILE_EXCL);
        return path.join(cache, image + '.EXE');
    }
    const prepared = await runOwned(process.execPath, [
        path.join(repo, 'test/integration/prepare-guest-probes.mjs'), 'win16',
        '--output-root', root, '--name', image
    ], {
        stdout: file('prepare.txt'), stderr: file('prepare.stderr.txt'), timeout: 310000
    });
    assert.equal(prepared.exit, 0, 'Win16 guest probe preparation failed');
    return file(image + '.EXE');
}

function records(bytes, signature, fields, count) {
    const width = 4 + fields.length * 2;
    assert.equal(bytes.length, width * count, 'Unexpected Win16 report size for ' + signature);
    return Array.from({ length: count }, (_, index) => {
        const offset = index * width;
        assert.equal(bytes.toString('ascii', offset, offset + 4), signature, 'Bad report signature');
        return Object.fromEntries(fields.map((field, column) => [field, bytes.readUInt16LE(offset + 4 + 2 * column)]));
    });
}

function phases(rows, expected) {
    assert.deepEqual(rows.map(row => row.phase), expected, 'Unexpected guest phase order');
    assert(rows.every(row => !row.errors), 'Guest probe reported errors');
    return rows.at(-1);
}

async function validate(bytes) {
    if (name === 'dc' || name === 'raw-spool') {
        const raw = name === 'raw-spool';
        const [row] = records(bytes, raw ? 'RAW1' : 'DCP1', raw ? ['openJob', 'closeJob'] : ['verifiedPaths', 'errors'], 1);
        writeJson(file('guest-report.json'), row);
        assert.deepEqual(row, raw ? { openJob: 0, closeJob: 0 } : { verifiedPaths: 63, errors: 0 });
        return raw ? 'PASS original raw OpenJob and CloseJob without a legacy profile' : 'PASS real Win16 DC, property, class-name and geometry paths';
    }
    if (name === 'print') {
        const rows = records(bytes, 'PRN1', ['phase', 'errors', 'normalCalls', 'cancelCalls', 'cancelled', 'deleted', 'freed', 'task'], 4);
        writeJson(file('guest-report.json'), rows);
        const last = phases(rows, [0, 1, 2, 2]);
        assert(last.normalCalls >= 1 && last.cancelCalls >= 1 && last.cancelled === 1 &&
            last.deleted === 2 && last.freed === 1 && last.task, 'Print callback, result or cleanup differed');
        await verifyPrintOutput(file('normal.pdf'), file('cancel.pdf'));
        writeJson(file('print-output.json'), { sha256: hashFile(file('normal.pdf')), cancelledOutput: false });
        return 'PASS real Win16 original HDC print and abort cleanup';
    }
    const common = name === 'common-dialog';
    const fields = common ? ['phase', 'errors', 'created', 'closed', 'hooks', 'leaving', 'task', 'dialog', 'destroyResult', 'isWindow']
        : ['phase', 'errors', 'initialized', 'terminated', 'text', 'shared', 'local', 'modal', 'failed', 'killed', 'leaving',
            'task', 'ds1', 'ds2', 'deferred', 'tabFocus', 'defaultCommands', 'cancelCommands', 'editKeys'];
    const rows = records(bytes, common ? 'CDL2' : 'DLG1', fields, common ? 5 : 8);
    writeJson(file('guest-report.json'), rows);
    const last = phases(rows, common ? [0, 1, 1, 1, 2] : [0, 1, 2, 3, 4, 5, 6, 7]);
    const expected = common ? { created: 3, closed: 2, hooks: 3, leaving: 1, isWindow: 0 }
        : { initialized: 6, text: 6, shared: 4, local: 2, modal: 2, failed: 1, killed: 1, leaving: 1, deferred: 2,
            tabFocus: 2, defaultCommands: 2, cancelCommands: 2, editKeys: 2 };
    for (const [field, count] of Object.entries(expected)) assert.equal(last[field], count, 'Dialog report differs: ' + field);
    assert(last.task && rows.every(row => row.task === last.task), 'Dialog task changed during the probe');
    if (common) assert(last.destroyResult, 'Common dialog destroy failed');
    else assert(last.ds1 && last.ds1 === last.ds2, 'Dialog DS identity changed');
    const task = last.task.toString(16).padStart(8, '0');
    const retirement = new RegExp('^\\d+ TaskRetirement .*task=' + task + ' stage=complete status=0\\r?$', 'gim');
    assert.equal([...fs.readFileSync(file('lifetime.txt'), 'utf8').matchAll(retirement)].length, 1, 'Dialog task did not retire exactly once');
    return common ? 'WOW_COMMON_DIALOG_GUEST_OK created=3 destroyed=2 hooks=3 task_exit=1'
        : 'WOW_DIALOG_GUEST_OK phases=8 init=6 modal=2 rollback=1 keyboard=2 retirement=1';
}

try {
    const probe = await prepare();
    const summary = await withPhysicalRuntimeStage(PackageRoot, observer, async (stage, binary) => {
        const tests = path.join(stage, 'tests');
        const inputs = [sourcePath, probe, observer, path.join(binary, 'WOW32.DLL')];
        if (trace) inputs.push(path.join(fs.realpathSync(PackageRoot), 'product-system32-manifest.json'));
        if (name === 'print') {
            const spool = path.join(binary, 'WINSPOOL.EXE');
            const approved = [
                'E4E787340F124476090ED0F22837D7D7ACAB37FD7BBE49DB46CAE9AC4944D535',
                'B54AF935980E4FC146DEABDC34CFE62AEB931D4571F35F9DCFCF4EA3D332973B'
            ];
            assert(approved.includes(hashFile(spool)), 'Require approved immutable WINSPOOL companion');
            inputs.push(spool);
        }
        if (debuggerImage) inputs.push(debuggerImage, path.join(repo, 'test/integration/observation/wow_exception_observer.c'));
        const hashes = inputs.map(file => ({ path: file, sha256: hashFile(file) }));
        writeJson(file('inputs.json'), hashes);

        const env = { ...process.env, TEMP: stage, TMP: stage, PATH: binary + ';' + path.join(process.env.SystemRoot, 'System32'),
            MVDM_OBSERVER_PRIVATE_DESKTOP: '1', MVDM_OBSERVER_OWN_JOB: '1' };
        if (trace) env.MVDM_WOW_WINDOW_TRACE_PATH = file('lifetime.txt');
        const observedArgs = [path.join(binary, 'run16.exe'), tests, file('observer.txt'), '--wait', path.join(tests, image + '.EXE'),
            '--observation-timeout-ms', name === 'print' ? '40000' : '30000'];
        assert(observedArgs.every(arg => !arg.includes('"')), 'Unsupported diagnostic argument spelling');
        const args = debuggerImage ? ['--exe', observer, observedArgs.map(arg => '"' + arg + '"').join(' '), file('exceptions.txt')] : observedArgs;
        const timeout = debuggerImage ? 135000 : name === 'print' ? 45000 : 35000;
        const primary = path.join(tests, image + '.BIN');
        try {
            const result = await runOwned(debuggerImage ?? observer, args, {
                stdout: file('observer.stdout.txt'), stderr: file('observer.stderr.txt'), timeout, env,
                onSpawn: pid => writeJson(file('observer-process.json'), { pid, start: new Date().toISOString(), arguments: args, timeout })
            });
            fs.writeFileSync(file('observer-exit.txt'), String(result.exit) + '\n');
            assert.equal(result.exit, 0, 'Guest observer failed');
            const observation = fs.readFileSync(file('observer.txt'), 'utf8');
            assert.match(observation, /^result=exited\r?$/m, 'Guest did not complete');
            if (normalExit) assert.match(observation, /^exit=0x00000000\r?$/m, 'Guest/launcher returned failure');
            const witness = name === 'raw-spool' && !fs.existsSync(primary) ? path.join(stage, image + '.BIN') : primary;
            const bytes = fs.readFileSync(witness);
            fs.writeFileSync(file('guest-report.bin'), bytes);
            const summary = await validate(bytes);
            for (const row of hashes) assert.equal(hashFile(row.path), row.sha256, 'Fixture input changed: ' + row.path);
            return summary;
        } catch (error) {
            if (fs.existsSync(primary)) fs.copyFileSync(primary, file('interim.bin'));
            throw error;
        }
    }, { testFiles: [probe], freshPackageIdentity: true, retireOwnedUsers: true });
    if (debuggerImage) {
        fs.writeFileSync(file('diagnostic.txt'), summary + '\n');
        console.log('Diagnostic observation complete: ' + summary);
    } else {
        fs.writeFileSync(file('result.txt'), summary + '\n');
        fs.writeFileSync(file('result.exit'), '0\n');
        console.log(summary);
    }
} catch (error) {
    fs.writeFileSync(file('failure.txt'), error.stack + '\n');
    fs.writeFileSync(file('result.exit'), '1\n');
    throw error;
}
