// @tool-integration isolated: process-tree deadlines and forced retirement
import assert from 'node:assert/strict';
import { spawn } from 'node:child_process';
import { once } from 'node:events';
import fs from 'node:fs';
import path from 'node:path';
import { setTimeout as delay } from 'node:timers/promises';
import { fileURLToPath } from 'node:url';

const script = fileURLToPath(import.meta.url);
const [mode, target, ...args] = process.argv.slice(2);

async function until(check, timeout = 5000) {
    const deadline = Date.now() + timeout;
    while (!check()) {
        assert(Date.now() < deadline, 'Timed out waiting for process witness');
        await delay(20);
    }
}

if (mode === 'parent') {
    // A live grandchild must outlast its parent without relying on a pipe
    // kept open by that parent. Publish its PID only after a real handshake.
    const child = spawn(process.execPath, ['-e', 'process.send(process.pid);setTimeout(()=>{},30000)'],
        {stdio:[0, 'ignore', 'ignore', 'ipc'], windowsHide:true});
    const [pid] = await once(child, 'message');
    assert.equal(pid, child.pid);
    child.disconnect();
    assert.equal(path.dirname(target), process.cwd());
    assert.equal(path.basename(target), args[0] + '.pid');
    fs.writeFileSync(target, String(pid), {flag:'wx'});
    if (args[0] === 'direct') {
        const chunks = [];
        for await (const chunk of process.stdin) chunks.push(chunk);
        console.log(JSON.stringify({ cwd: process.cwd(), args: args.slice(1), input: Buffer.concat(chunks).toString() }));
        console.error('standard-error-witness');
        child.unref();
        process.exitCode = 77;
    } else await delay(30000);
} else {
    const { test } = await import('node:test');
    const { withScratchDirectory } = await import('../../support/output-path.mjs');
    const { headlessRun } = await import('../../../tools/build/headless-run.mjs');
    test('headless-run arguments, streams, exit status and descendant cleanup',
        () => withScratchDirectory('headless', out => checkSupervisor(out, headlessRun)));
}

async function checkSupervisor(out, headlessRun) {
    function start(argv, timeout, input) {
        const command = headlessRun(process.execPath, [script, ...argv], timeout);
        const processHandle = spawn(command.executable, command.args, { cwd: out, windowsHide: true });
        processHandle.stdin.end(input);
        let stdout = '';
        let stderr = '';
        processHandle.stdout.setEncoding('utf8').on('data', data => stdout += data);
        processHandle.stderr.setEncoding('utf8').on('data', data => stderr += data);
        const done = new Promise((resolve, reject) => {
            processHandle.once('error', reject);
            processHandle.once('close', (code, signal) => resolve({ code, signal, stdout, stderr }));
        });
        return { processHandle, done };
    }
    function alive(pid) {
        try { process.kill(pid, 0); return true; }
        catch (error) { if (error.code === 'ESRCH') return false; throw error; }
    }
    const argumentList = ['', 'a b', 'a"b', 'trailing path\\', '鼠标'];
    const input = 'standard-input-witness\n';
    for (const scenario of ['direct', 'timeout', 'forced']) {
        const witness = path.join(out, scenario + '.pid');
        const argv = ['parent', witness, scenario];
        if (scenario === 'direct') argv.push(...argumentList);
        // The deadline is the injected fault. The witness and teardown
        // deadlines remain independent and the descendant sleeps for 30 s.
        const deadline = scenario === 'timeout' ? 600 : 10000;
        const started = performance.now();
        const child = start(argv, deadline, scenario === 'direct' ? input : undefined);
        let pid;
        try {
            // Only the forced kill needs a live signal. Normal exit and
            // timeout both leave the PID receipt available after close.
            if (scenario === 'forced') await until(() => fs.existsSync(witness) && fs.statSync(witness).size > 0);
            else await child.done;
            pid = Number(fs.readFileSync(witness, 'utf8'));
            assert(Number.isSafeInteger(pid) && pid > 0);
            if (scenario === 'forced') {
                assert(alive(pid), 'Descendant did not start before supervisor termination');
                assert(child.processHandle.kill());
            }
            const status = await child.done;
            if (scenario === 'direct') {
                assert.equal(status.code, 77);
                assert.deepEqual(JSON.parse(status.stdout), { cwd: out, args: argumentList, input });
                console.log('PASS standard input forwarding');
                assert.match(status.stderr, /standard-error-witness/);
                console.log('PASS argument vector, current directory, stdout/stderr and exit 77');
            } else if (scenario === 'timeout') {
                assert.equal(status.code, 124);
                assert(performance.now() - started >= deadline, 'Supervisor returned before the deadline');
            }
            await until(() => !alive(pid));
            console.log('PASS descendant cleanup after ' + scenario);
        } finally {
            if (pid && alive(pid)) process.kill(pid);
            if (child.processHandle.exitCode === null && child.processHandle.signalCode === null) {
                child.processHandle.kill();
                await child.done;
            }
        }
    }
}
