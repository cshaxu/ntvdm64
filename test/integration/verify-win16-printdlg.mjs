import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { withPhysicalRuntimeStage } from './observation/runtime-package.mjs';

const { PackageRoot, Observer, BuildRoot, Case = 'all' } =
    fixtureOptions(['PackageRoot', 'Observer', 'BuildRoot'], ['Case']);
const variants = {
    cancel: {
        image: 'PDCANCEL', header: 'PDC1', extra: ['hooks', 'freed'],
        valid: row => !row.result && !row.extendedError && row.hooks && row.freed
    },
    default: {
        image: 'PDGPROBE', header: 'PDG1', extra: ['devMode', 'devNames', 'freeDevMode', 'freeDevNames'],
        valid: row => row.result && !row.extendedError && row.devMode && row.devNames && !row.freeDevMode && !row.freeDevNames
    }
};
assert(Case === 'all' || Object.hasOwn(variants, Case), 'Expected cancel, default or all');
const observer = fs.realpathSync(Observer);
const packageRoot = fs.realpathSync(PackageRoot);
const root = freshEvidence('BuildRoot', ['--build-root', BuildRoot]);

for (const [name, variant] of Object.entries(variants)) {
    if (Case !== 'all' && Case !== name) continue;
    const evidence = path.join(root, name);
    fs.mkdirSync(evidence);
    const { image, header, extra, valid } = variant;
    try {
        const prepared = await runOwned(process.execPath, [path.join(repo, 'test/integration/prepare-guest-probes.mjs'),
            'win16', '--output-root', evidence, '--name', image], { stdout: path.join(evidence, 'prepare.txt'), timeout: 310000 });
        assert.equal(prepared.exit, 0, 'PrintDlg fixture preparation failed');
        const probe = path.join(evidence, image + '.EXE');
        await withPhysicalRuntimeStage(packageRoot, observer, async (stage, binary) => {
            const tests = path.join(stage, 'tests');
            const guest = path.join(tests, image + '.EXE');
            const report = path.join(evidence, 'observer.txt');
            const source = path.join(repo, 'test/integration/observation/win16_printdlg_' + name + '_probe.asm');
            writeJson(path.join(evidence, 'inputs.json'),
                [source, probe, path.join(binary, 'WOW32.DLL')].map(file => ({ path: file, sha256: hashFile(file) })));
            const result = await runOwned(observer,
                [path.join(binary, 'run16.exe'), tests, report, '--wait', guest, '--observation-timeout-ms', '30000'], {
                    stdout: report + '.stdout', stderr: report + '.stderr', timeout: 40000,
                    env: { ...process.env, TEMP: stage, TMP: stage, PATH: binary + ';' + path.join(process.env.SystemRoot, 'System32'),
                        MVDM_OBSERVER_PRIVATE_DESKTOP: '1', MVDM_OBSERVER_OWN_JOB: '1' }
                });
            assert.equal(result.exit, 0, 'PrintDlg observer failed');
            assert.match(fs.readFileSync(report, 'utf8'), /^result=exited\r?$/m, 'PrintDlg probe did not complete');
            const witness = [tests, stage].map(folder => path.join(folder, image + '.BIN')).find(file => fs.existsSync(file));
            assert(witness, 'PrintDlg probe did not write its report');
            const bytes = fs.readFileSync(witness);
            fs.writeFileSync(path.join(evidence, 'guest-report.bin'), bytes);
            assert.equal(bytes.length, 10 + 2 * extra.length);
            assert.equal(bytes.toString('ascii', 0, 4), header);
            const row = { result: bytes.readUInt16LE(4), extendedError: bytes.readUInt32LE(6) };
            extra.forEach((field, index) => { row[field] = bytes.readUInt16LE(10 + 2 * index); });
            writeJson(path.join(evidence, 'guest-report.json'), row);
            assert(valid(row), 'Original PrintDlg ' + name + ' contract failed: ' + JSON.stringify(row));
        }, { testFiles: [probe], freshPackageIdentity: true, retireOwnedUsers: true });
        fs.writeFileSync(path.join(evidence, 'result.exit'), '0\n');
        console.log('PASS original PrintDlg ' + name + ' and guest handle retirement');
    } catch (error) {
        fs.writeFileSync(path.join(evidence, 'failure.txt'), error.stack + '\n');
        fs.writeFileSync(path.join(evidence, 'result.exit'), '1\n');
        throw error;
    }
}
