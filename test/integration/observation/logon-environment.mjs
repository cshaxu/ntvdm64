import assert from 'node:assert/strict';
import { spawn } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { writeJson } from '../../support/fixture-process.mjs';

// Do not leave the captured block in the environment inherited by guests.
const prepared = JSON.parse(process.env.NTVDM_TEST_LOGON || 'null');
delete process.env.NTVDM_TEST_LOGON;

export async function readLogonEnvironment(image, processRecord) {
    const executable = fs.realpathSync(image);
    if (prepared) {
        const source = JSON.parse(fs.readFileSync(prepared.receipt, 'utf8'));
        assert.equal(source.image, executable, 'Wrong architecture for logon environment');
        writeJson(processRecord, { ...source, reused: prepared.receipt });
        return prepared.entries.slice();
    }
    const started = new Date().toISOString();
    return new Promise((resolve, reject) => {
        const child = spawn(executable, [], { windowsHide: true, stdio: ['ignore', 'pipe', 'ignore'] });
        const chunks = [];
        let bytes = 0;
        let failure;
        const stop = error => {
            failure ??= error;
            if (child.exitCode === null && child.signalCode === null) child.kill();
        };
        const timer = setTimeout(() => stop(new Error('Environment reader deadline')), 10000);
        child.once('spawn', () => {
            try { writeJson(processRecord, { pid: child.pid, started, image: executable }); }
            catch (error) { stop(error); }
        });
        child.stdout.on('data', chunk => {
            bytes += chunk.length;
            if (bytes > 2 * 1024 * 1024) stop(new Error('Environment block exceeds input limit'));
            else chunks.push(chunk);
        });
        child.once('error', error => { failure ??= error; });
        child.once('close', exit => {
            clearTimeout(timer);
            if (failure) return reject(failure);
            if (exit !== 0) return reject(new Error('Current-token environment query failed: ' + exit));
            const block = Buffer.concat(chunks).toString('utf16le');
            if (bytes % 2 || !block.endsWith('\0\0')) return reject(new Error('Invalid environment block terminator'));
            resolve(block.split('\0').filter(Boolean));
        });
    });
}

if (process.argv[1] && path.resolve(process.argv[1]) === fileURLToPath(import.meta.url)) {
    const [image, record, ...rest] = process.argv.slice(2);
    assert(image && record && !rest.length, 'Expected native environment probe and process receipt path');
    assert(!process.stdout.isTTY, 'Environment data must be captured by the calling test');
    process.stdout.write(JSON.stringify(await readLogonEnvironment(image, record)));
}

export async function logonEnvironmentVariables(image, receipt) {
    const pairs = (await readLogonEnvironment(image, receipt)).map(entry => {
        const equals = entry.indexOf('=', 1);
        assert(equals > 0, 'Malformed environment entry');
        return [entry.slice(0, equals), entry.slice(equals + 1)];
    });
    return Object.fromEntries(pairs);
}
