import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { setTimeout as delay } from 'node:timers/promises';
import { buildFixture, freshEvidence, hashFile, repo, runOwned, writeJson } from './fixture-process.mjs';

const root = freshEvidence('BuildRoot');
const executable = path.join(root, 'probe.exe');
const normal = path.join(root, 'normal.pdf');
const cancel = path.join(root, 'cancel.pdf');
const args = [normal, cancel];
try {
    const build = await buildFixture(['x86', 'wow-print-provider'], { stdout: path.join(root, 'build.log') });
    assert.equal(build.exit, 0, 'Native print provider probe build failed');
    fs.copyFileSync(path.join(repo, 'build/.ninja/fixtures-x86/wow-print-provider.exe'), executable);
    const system = path.join(process.env.SystemRoot, 'SysWOW64');
    const inputs = [path.join(repo, 'test/observation/wow_print_provider_probe.c'), executable,
        path.join(system, 'gdi32.dll'), path.join(system, 'gdi32full.dll')];
    writeJson(path.join(root, 'inputs.json'), inputs.map(file => ({ path: file, sha256: hashFile(file) })));
    const stdout = path.join(root, 'probe.out');
    const result = await runOwned(executable, args, {
        stdout, stderr: path.join(root, 'probe.err'), timeout: 30000,
        onSpawn: pid => writeJson(path.join(root, 'process.json'), { pid, args, started: new Date().toISOString(), timeoutMs: 30000 })
    });
    assert.equal(result.exit, 0, 'Print provider callback contract failed');
    assert.match(fs.readFileSync(stdout, 'utf8'), /PRINT_PROVIDER result=0 calls=[1-9]\d* foreign=0 outside=0 cancellations=[1-9]\d*/);
    const deadline = Date.now() + 5000;
    let bytes;
    do {
        try { bytes = fs.readFileSync(normal); } catch (error) {
            if (!['ENOENT', 'EACCES', 'EBUSY'].includes(error.code)) throw error;
        }
        if (bytes?.length >= 5) break;
        await delay(50);
    } while (Date.now() < deadline);
    assert.equal(bytes?.toString('ascii', 0, 5), '%PDF-', 'Normal document did not produce PDF');
    assert(!fs.existsSync(cancel), 'Cancelled document unexpectedly produced a PDF');
    writeJson(path.join(root, 'output.json'), { path: normal, sha256: hashFile(normal) });
    fs.writeFileSync(path.join(root, 'exit.txt'), '0\n');
} catch (error) {
    fs.writeFileSync(path.join(root, 'error.txt'), error.stack + '\n');
    fs.writeFileSync(path.join(root, 'exit.txt'), '1\n');
    throw error;
}
