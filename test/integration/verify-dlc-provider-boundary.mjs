import { ownedDesktop } from '../support/integration-process.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { hashFile, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { saveRuntimeManifest } from './observation/runtime-package.mjs';

export async function verifyDlc(root, binary, input, observer, out) {
    fs.mkdirSync(out);
    for (const provider of [path.join(binary, 'DLCAPI.DLL'), path.join(process.env.WINDIR, 'SysWOW64/DLCAPI.DLL')]) {
        assert(!fs.existsSync(provider), 'DLC provider present; unavailable-provider assumption invalid');
    }
    saveRuntimeManifest(root, path.join(out, 'manifest.json'));
    const tests = path.join(root, 'tests');
    const probe = path.join(tests, 'VDMDLC.COM');
    assert.equal(hashFile(probe), hashFile(input), 'Staged DLC probe differs');
    const env = Object.fromEntries(Object.entries(process.env).filter(([key]) => !/^(MVDM_OBSERVER_|PATH$)/i.test(key)));
    Object.assign(env, { TEMP: root, TMP: root, PATH: binary + ';' + path.join(process.env.SystemRoot, 'System32'),
        ...ownedDesktop });
    const report = path.join(out, 'observer.txt');
    const result = await runOwned(observer, [path.join(binary, 'run16.exe'), tests, report, '--wait', probe,
        '--observation-timeout-ms', '30000'], { cwd: tests, env, timeout: 35000,
        stdout: report + '.stdout', stderr: report + '.stderr' });
    const lines = fs.readFileSync(report, 'utf8').split(/\r?\n/);
    assert(result.exit === 0 && lines.includes('result=exited') && lines.includes('exit=0x00000000'),
        'DLC probe did not complete normally');
    assert.match(fs.readFileSync(report + '.console.txt', 'utf8').replaceAll('\0', ''), /DLC-REAL-RESULT=\s*07/);
    const inputs = [path.join(repo, 'test/integration/observation/vdmredir_dlc_probe.asm'), probe, path.join(binary, 'VDMREDIR.DLL')]
        .map(file => ({ file, sha256: hashFile(file) }));
    writeJson(path.join(out, 'result.json'), { result: 'pass', status: '07', exit: 0,
        scope: 'Original unavailable-provider status', inputs });
    console.log('PASS real DOS DLC returns original unavailable-provider status 07');
}
