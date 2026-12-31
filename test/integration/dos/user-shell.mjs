import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { runConsole } from '../observation/console-receipt.mjs';
import { testMedia } from '../../support/test-media.mjs';
import { guestPayload } from '../../support/guest-payload.mjs';
import { setTimeout as delay } from 'node:timers/promises';
import { pinTestProcess } from '../observation/pinned-test-process.mjs';
import { randomUUID } from 'node:crypto';
import { once, on } from 'node:events';
import { createServer } from 'node:net';
import { withPhysicalRuntimeStage } from '../observation/runtime-package.mjs';
import { fixtureOptions, repo, runOwned } from '../../support/fixture-process.mjs';
import { verifiedGuestCommandBanner } from '../../support/guest-archive.mjs';
import { execFileSync, privateDesktop } from '../../support/integration-process.mjs';
const read = file => fs.readFileSync(file, 'utf8').replace(/^\uFEFF/, '');

function script(root, name, lines) {
    fs.writeFileSync(path.join(root, name),
        ['@echo off', ...lines, ''].join('\r\n'), { flag: 'wx', encoding: 'latin1' });
}

function shellEnvironment(bin) {
    const env = Object.fromEntries(Object.entries(process.env).filter(([key]) => !/^MVDM_OBSERVER_/i.test(key)));
    env.PATH = bin + ';' + path.join(env.SystemRoot, 'System32');
    return env;
}

// Both real shells must be live before either starts its final editor.
export function checkPair(outputs) {
    const [a,b] = ['console','window'].map(surface => {
        const rows = [...outputs[surface].matchAll(/^COMMAND session (.+)$/gm)];
        assert.equal(rows.length, 1, surface + ' start receipt');
        const start = JSON.parse(rows[0][1]);
        assert.equal(start.surface, surface);
        return start;
    });
    assert.notEqual(a.instance,b.instance);
    assert.notEqual(a.pid,b.pid);
    assert.notEqual(a.root,b.root);
    const overlap = Math.min(a.finished, b.finished) - Math.max(a.ready, b.ready);
    assert(overlap > 0, 'No simultaneous DOS prompts');
    if (process.env.NTVDM_TRACE_ENTRY) console.log('COMMAND overlap ms', Math.round(overlap));
}

async function closeConsole(root, launcher, observer, banner) {
    const start = Date.now();
    const stopped = await runConsole(observer, [launcher, root, '-', 'COMMAND.COM',
        '--observe-console-input-text', 'exit\r', '--observation-timeout-ms', '20000'],
        { cwd: root, env: { ...shellEnvironment(path.dirname(launcher)), ...privateDesktop,
            MVDM_OBSERVER_CLOSE_CONSOLE: '1' }, timeout: 45000 });
    assert.equal(stopped.exit >>> 0, 0xc000013a, stopped.stderr);
    assert(stopped.snapshots['pre-input-console.txt'].text.includes(banner));
    console.log('DOS close ms', Date.now() - start);
}

if (import.meta.main) {
    const { PackageRoot, Observer, Surface, Monitor } =
        fixtureOptions(['PackageRoot', 'Observer', 'Surface'], ['Monitor']);
    assert(['window', 'console', 'native', 'streams'].includes(Surface));
    assert.equal(Surface === 'native', Boolean(Monitor));
    await withPhysicalRuntimeStage(PackageRoot, Observer,
        async (root, bin, retire, _, queryPid) => {
            if (Surface === 'streams') return redirect(root, bin, Observer);
            if (Monitor) return runNative(root, bin, Observer, retire, Monitor);
            await runShellSession(root, bin, Observer, Surface, queryPid);
        },
        { retireOwnedUsers: true, serialRetirement: Boolean(Monitor) });
}

async function runShellSession(root, bin, observer, surface, queryPid) {
    const banner = verifiedGuestCommandBanner(path.join(bin, 'COMMAND.COM'));
    // Reopen COMMAND in the same instance. Its initial CD, interactive
    // commands and final EXIT witness recovery before and after real work.
    if (surface === 'console') await closeConsole(root, path.join(bin, 'run16.exe'), observer, banner);
    const {env, source} = prepareShell(root, bin, surface);
    const run = () => exerciseShell(root, bin, observer, surface, env, banner, queryPid);
    if (surface === 'console') await consoleFiles(root, bin, source, run, banner);
    else await windowLocale(root, bin, source, run);
}

function prepareShell(root, bin, surface) {
    const env = shellEnvironment(bin);
    const payload = new Set([testMedia('DOS')]);
    for (const name of surface === 'window' ? ['MATCH.COM', 'PAGES.COM', 'DBCS.COM'] : ['WKSTA.COM'])
        payload.add(path.dirname(guestPayload(root, path.join(repo, 'assets/test/dos', name))));
    if (surface === 'window') payload.add(path.dirname(guestPayload(root, path.join(repo, 'assets/release/NLSSET.COM'))));
    payload.delete(root);
    env.PATH = [...payload, env.PATH].join(';');
    env.PROJECT = 'DOSWORK';
    // The same report task has a match on Console and an empty selection on Window.
    // Exercise a binary stream containing EOF and NUL across a 64 KiB boundary.
    const source = Buffer.alloc(65539);
    for (let i = 0; i < source.length; i++) source[i] = i & 255;
    fs.writeFileSync(path.join(root, 'input.dat'), source, { flag: 'wx' });
    fs.mkdirSync(path.join(root, surface));
    script(root, 'report.bat', [
        'cd %1', 'cd >..\\cwd.txt', 'cd ..',
        'call select.bat %1 %2',
        'if errorlevel 2 goto end',
        'if errorlevel 1 goto empty',
        '>>%1.out echo matched',
        'goto end',
        ':empty',
        '>>%1.out echo empty',
        ':end'
    ]);
    script(root, 'select.bat', ['echo %1 %project%|find "%2" >%1.out']);
    script(root, 'host.cmd', [
        '>%1.win echo %project%',
        'if "%1"=="window" goto done',
        'echo report started', 'echo no rows 1>&2', 'echo reading input',
        'more <nul', 'echo report ended',
        ':done', 'exit /b 23'
    ]);
    script(root, 'send.bat', [
        'cmd.exe /d /c host.cmd %1',
        'if errorlevel 24 goto end',
        'if errorlevel 23 >>%1.win echo returned',
        ':end'
    ]);
    return {env, source};
}

async function exerciseShell(root, bin, observer, surface, env, banner, queryPid) {
    const launcher = path.join(bin, 'run16.exe');
    const input = { ...env, MVDM_OBSERVER_MILESTONE_INPUT: '1' };
    if (surface === 'window') Object.assign(input, privateDesktop, { MVDM_OBSERVER_WINDOW_INPUT: '1' });
    else {
        // DOS/4GW's runtime cannot copy a full developer shell environment (R6009).
        for (const key of Object.keys(input))
            if (!/^(SystemRoot|WINDIR|COMSPEC|TEMP|TMP|PROJECT|MVDM_OBSERVER_MILESTONE_INPUT)$/i.test(key))
                delete input[key];
        input.PATH = path.join(root, 'lookup') + ';' + env.PATH;
    }
    const document = 'x.txt';
    const file = path.join(root, document);
    fs.writeFileSync(file, 'original\r\n', { flag: 'wx' });
    // Both batches have file and screen witnesses. Keep FILES in its
    // child COMMAND so the final PICK.BAT cannot replace WORK.BAT.
    script(root, 'work.bat', surface === 'window'
        ? ['call report window pane', 'call send window', 'command /c locale.bat', 'pages']
        : ['command /c files.bat', 'call report console sole', 'call send console']);
    const commands = surface === 'console' ? ['cd','echo %project%','command','exit','work'] : ['missing','ver','work'];
    if (process.env.NTVDM_TRACE_ENTRY) input.MVDM_OBSERVER_PERFORMANCE = '1';
    const begin = Date.now();
    const controller = new AbortController();
    const { signal } = controller;
    const capture = {};
    const first = Promise.withResolvers();
    const guest = runConsole(observer, [launcher, root, '-', surface === 'window' ? 'pages.pif' : 'COMMAND.COM',
        '--observe-console-input-text', [...commands, ''].join('\r'), '--edit-document', document,
        '--observation-timeout-ms', '20000'],
        { cwd: root, env: input, timeout: 55000, signal, capture,
            onSnapshot(name) { if (name === 'line-01') first.resolve(true); } });
    async function sound() {
        if (surface !== 'window') return;
        assert(await Promise.race([first.promise, guest.then(() => false)]), 'Missing first command receipt');
        const pid = await queryPid('worker');
        assert.notEqual(pid, '0', 'Missing DOS audio worker');
        const audio = await runOwned(path.join(repo, 'assets/test/host/audio-output-observer.exe'),
            ['-', String(pid)], { timeout: 70000, signal });
        assert.equal(audio.exit, 0, audio.stderr + audio.stdout.slice(-600));
        assert.match(audio.stdout, /result=PASS .*tones=2/);
    }
    const audio = sound();
    let result;
    try {
        [result] = await Promise.all([guest.then(observed => {
            assert.equal(observed.exit, 0, surface + ' ' + capture.stderr.slice(-2000));
            const {stdout, snapshots} = observed;
            assert.match(stdout, /^scripted-console-input=delivered\b/m,
                capture.stderr.slice(-2000) + (snapshots.game?.text ?? '') +
                (snapshots.final?.text.slice(-2300) ?? '') + stdout.slice(-720));
            return observed;
        }), audio]);
    } finally {
        controller.abort();
        await Promise.allSettled([guest, audio]);
    }
    return verifyShell({root, surface, banner, file, capture, commands, begin, result});
}

function verifyShell({root, surface, banner, file, capture, commands, begin, result}) {
    const receipt = result.stdout, snapshots = result.snapshots;
    assert.equal(read(file), 'notesoriginal\r\n', capture.stderr.slice(-2200));
    assert.equal(read(path.join(root, surface + '.out')),
        surface === 'console' ? 'console DOSWORK\r\nmatched\r\n' : 'empty\r\n');
    const final = snapshots.final.text;
    assert.match(final, /bytes total/i);
    assert.match(final, />exit\b/i);
    assert.equal(read(path.join(root, surface + '.win')), 'DOSWORK\r\nreturned\r\n');
    assert.match(receipt, /^result=exited\r?$/m);
    assert.equal(Number(/^exit=(0x[0-9a-f]+)/im.exec(receipt)?.[1]), 1);
    const keys = /^window-key-message-count=(\d+) window-enter-count=(\d+)/m.exec(receipt);
    assert.equal(Number(keys[1]) > 0, surface === 'window');
    assert.equal(Number(keys[2]), surface === 'window' ? commands.length + 5 : 0);
    assert.match(receipt, /^window-key-failure=none error=0 /m);
    assert.equal(read(path.join(root, 'cwd.txt')).trim().toLowerCase(), path.join(root,surface).toLowerCase());
    const start = { surface, root, instance: process.pid,
        ready: snapshots['line-01'].at,
        finished: snapshots.shell.at, pid: Number(/^pid=(\d+)/m.exec(receipt)[1]) };
    console.log('COMMAND session', JSON.stringify(start));
    if (process.env.NTVDM_TRACE_ENTRY) {
        for (const [,phase,at,wait] of receipt.matchAll(/^performance phase=([\w-]+) elapsed-ms=(\d+) wait-ms=(\d+)/gm))
            console.log(surface + ' ' + phase + ' ' + at + ' ms ' + wait);
        // Snapshot boundaries share one guest. A line for the final WORK
        // command acknowledges input only; shell proves its completion.
        const prompt = snapshots[surface === 'console' ? 'line-04' : 'line-02'].at;
        const end = snapshots.final.at;
        console.log(surface, 'ready ms', Math.round(start.ready - begin));
        console.log(surface, 'commands ms', Math.round(prompt - start.ready));
        console.log(surface, 'work ms', Math.round(start.finished - prompt));
        if (snapshots.game) {
            console.log(surface, 'edit and game ms', Math.round(snapshots.game.at - start.finished));
            console.log(surface, 'return and MEM ms', Math.round(end - snapshots.game.at));
        } else console.log(surface, 'edit and MEM ms', Math.round(end - start.finished));
        console.log(surface, 'completion ms', Date.now() - end);
    }
    const streams = snapshots.shell.text.replace(/^\[\d+\] ?/gm, '');
    const screen = surface === 'console' ? snapshots['line-04'].text.replace(/^\[\d+\] ?/gm, '') : streams;
    assert(screen.includes(banner));
    return {screen: screen.replace(/\r/g, ''), streams};
}

async function consoleFiles(root, bin, source, run, banner) {
    const search = path.join(root, 'lookup');
    fs.mkdirSync(search);
    fs.copyFileSync(path.join(repo, 'assets/test/dos/EXIT37.COM'), path.join(search, 'pick.com'));
    fs.copyFileSync(path.join(bin, 'MEM.EXE'), path.join(search, 'pick.exe'));
    script(root, 'lookup/pick.bat', ['echo batch>>picked.txt']);
    const extender = path.resolve(process.env.NTVDM_DOS4GW_ROOT || 'O:/assets/nesticle');
    const dos4gw = guestPayload(root, path.join(extender, 'DOS4GW.EXE'));
    const app = guestPayload(root, path.join(extender, 'NESTICLE.EXE'));
    script(root, 'files.bat', [
        'wksta.com >network.txt', 'if errorlevel 1 goto end',
        dos4gw + ' ' + app + ' -h >options.txt',
        'md work', 'cd work', 'copy /b ..\\input.dat raw.dat >nul',
        'dir /b *.dat >..\\first.lst', 'ren raw.dat final.dat',
        'dir /b *.dat >..\\last.lst', 'copy /b final.dat ..\\copy.dat >nul',
        'del final.dat', 'cd ..', 'rd work',
        'pick', 'if errorlevel 38 goto end', 'if not errorlevel 37 goto end',
        'echo com>picked.txt', 'del lookup\\pick.com',
        'pick >picked.mem', 'del lookup\\pick.exe', 'pick', ':end'
    ]);
    const {screen: consoleText, streams} = await run();
    assert.match(consoleText, />cd\s+[^]*>exit\b/i);
    assert.equal(read(path.join(root, 'first.lst')).toLowerCase(), 'raw.dat\r\n');
    assert.equal(read(path.join(root, 'last.lst')).toLowerCase(), 'final.dat\r\n');
    assert(fs.readFileSync(path.join(root, 'copy.dat')).equals(source), 'Binary COPY changed the data');
    assert(!fs.existsSync(path.join(root, 'work')));
    assert.equal(read(path.join(root, 'picked.txt')), 'com\r\nbatch\r\n');
    assert.match(read(path.join(root, 'picked.mem')), /bytes total/i);
    assert(consoleText.split('\n').some(line => line.trimEnd().toLowerCase() === root.toLowerCase()));
    assert.equal(read(path.join(root, 'network.txt')), 'LAN Manager 2.1\r\n');
    assert.match(read(path.join(root, 'options.txt')), /disablelfn/i, streams);
    assert.match(streams, /report started\s+no rows\s+reading input\s+report ended/i);
    assert.match(consoleText, />echo %project%\s+DOSWORK\s+.*>command\b/i);
    assert.equal(consoleText.split(banner).length, 3);
    assert.equal(consoleText.match(/>exit\b/gi)?.length, 1);
}

async function windowLocale(root, bin, source, run) {
    const profile = path.join(root, 'pages.pif');
    const startup = path.join(root, 'pages.nt');
    fs.copyFileSync(path.join(bin, 'AUTOEXEC.NT'), startup);
    fs.appendFileSync(startup, '\r\n%SystemRoot%\\system32\\kb16.com US,437,%SystemRoot%\\system32\\keyboard.sys\r\n' +
        '%SystemRoot%\\system32\\nlsfunc.exe %SystemRoot%\\system32\\country.sys\r\n');
    const guestName = '\xd6\xd0\xce\xc4.dat'; // 中文.dat in CP936
    script(root, 'locale.bat', [
        'share.exe', 'if errorlevel 1 goto end', 'echo share>locale.ok',
        'nlsset 86 936', 'if errorlevel 1 goto end', 'echo 936>>locale.ok',
        'dbcs', 'if errorlevel 1 goto end', 'echo dbcs>>locale.ok',
        'copy /b input.dat ' + guestName + ' >nul',
        'dir /b ' + guestName + ' >name.lst',
        'copy /b ' + guestName + ' result.dat >nul',
        'nlsset 1 437', 'if errorlevel 1 goto end',
        'echo 437>>locale.ok', ':end'
    ]);
    execFileSync(path.join(repo, 'assets/release/PIF.EXE'), ['create', profile, '--title', 'Pages',
        '--program', path.join(bin, 'COMMAND.COM'), '--directory', root, '--arguments', '',
        '--config', path.join(bin, 'CONFIG.NT'), '--autoexec', startup,
        '--w386-max-ems', '4096', '--w386-max-xms', '8192', '--close-on-exit']);
    const {screen: windowText} = await run();
    assert.match(windowText, />missing\s+'missing' is not recognized as an internal or external command[^]*>ver\s+Microsoft Windows \[Version/i);
    assert.equal(windowText.match(/is not recognized/gi)?.length, 1);
    const locale = path.join(root, 'locale.ok');
    assert.equal(fs.existsSync(locale) && read(locale), 'share\r\n936\r\ndbcs\r\n437\r\n', windowText);
    assert.match(windowText, /1040 KiB verified/);
    // DBCS.COM independently requires active 936 and system OEM 437.
    assert(fs.readFileSync(path.join(root, '╓╨╬─.DAT')).equals(source));
    assert.equal(fs.readFileSync(path.join(root, 'name.lst'), 'latin1'), guestName.slice(0, 4) + '.DAT\r\n');
    assert(fs.readFileSync(path.join(root, 'result.dat')).equals(source));
}

function checkCarrier(rows, worker, {pid, nodes, after}) {
    assert.equal(worker.pid, pid);
    assert.equal(worker.stack, 1);
    const matches = nodes.filter(row => row.relation === 1);
    assert.equal(matches.length, 1);
    const [node] = matches;
    assert(node.node && !node.parent && node.image && node.source === 1 && node.kind === worker.kind);
    assert(rows.some(row => row.category === 5 && row.kind === worker.kind && row.pid === node.pid && row.image === worker.image));
    const current = after.find(row => row.key === worker.key);
    assert(current && current.stack === 1 && current.state === worker.state);
}

async function inspectCarrier(monitor, kind, capture) {
    async function query(...args) {
        const result = await runOwned(monitor, [...args, '--id=' + process.pid], {timeout: 18000});
        assert.equal(result.exit, 0, result.stderr);
        return result.stdout;
    }
    const trace = capture ? JSON.parse(await query('--carrier-json', String(kind))) : null;
    const rows = trace ? trace.before : JSON.parse(await query('--tree-json'));
    const native = rows.filter(r => r.category === 2 && [2, 3].includes(r.kind));
    assert.equal(native.length, 1);
    const [carrier] = native;
    assert.equal(carrier.kind, kind);
    assert(carrier.depth === 1 && /^cmd\.exe$/i.test(path.basename(carrier.image)));
    if (trace) checkCarrier(rows, carrier, trace);
    return carrier.pid;
}

async function observeCmd(cwd, bin, observer, monitor, run, wide) {
    const pipe = '\\\\.\\pipe\\NtvTestCmd-' + randomUUID();
    const image = name => path.join(bin, name + '.exe');
    const system = name => path.join(process.env.SystemRoot, 'System32', name + '.exe');
    const phases = wide ? ['wide'] : ['leaf', 'inner', 'outer'];
    const cmd32 = path.join(process.env.SystemRoot, 'SysWOW64', 'cmd.exe');
    const batch = name => path.join(cwd, name + '.cmd');
    for (const [i, name] of phases.entries()) fs.writeFileSync(batch(name), [
        '@echo off',
        ...(i ? ['"' + image('run16') + '" "' + (i === 1 ? cmd32 : system('cmd')) + '" /d /c "' + batch(phases[i - 1]) + '"',
            'if errorlevel 1 exit /b 81'] : []),
        'set "ack="', 'set /p "ack=" <' + pipe,
        'if not "%ack%"=="' + name + '" exit /b 82',
        'echo TREE-' + name + '-OK', 'exit /b ' + (i === 2 ? 23 : 0), ''
    ].join('\r\n'), {encoding: 'ascii', flag: 'wx'});
    // CMD itself holds each phase at SET /P. Opening stdin signals readiness;
    // the matching reply releases only that phase after the carrier checks.
    const controller = new AbortController();
    const server = createServer({allowHalfOpen: true}, socket => {
        socket.once('error', error => controller.abort(error));
    });
    server.listen(pipe);
    await once(server, 'listening');
    const clients = on(server, 'connection', {signal: controller.signal});
    const job = run(controller.signal);
    let client;
    let pin;
    try {
        for (const [i, name] of phases.entries()) {
            const next = await Promise.race([clients.next(), job.then(() => null),
                delay(12000, null, {signal:controller.signal, ref:false})]);
            assert(next?.value, 'Missing CMD phase ' + name);
            [client] = next.value;
            const kind = wide || i === 1 ? 3 : 2;
            const begin = performance.now();
            const pid = await inspectCarrier(monitor, kind, wide || name === 'outer');
            pin ??= await pinTestProcess(observer, pid, image('ntvwm'));
            assert(pin.alive() && pin.pid === pid);
            if (process.env.NTVDM_TRACE_ENTRY) console.log('CMD carrier', name, 'ms', Math.round(performance.now() - begin));
            client.end(name + '\r\n');
        }
        return await job;
    } finally {
        clients.return();
        controller.abort();
        client?.destroy();
        server.close();
        await pin?.close();
        await Promise.allSettled([job]);
    }
}

async function redirect(root, bin, observer) {
    const env = shellEnvironment(bin);
    // A redirected invocation from the outer CMD must not acquire a
    // console or expand the pipeline inside the child. Keep one shell.
    // VER and the first redirected line share stdout. Append and the pipe
    // still require their own launcher handles in the outer CMD.
    script(root, 'first.cmd', ['ver', 'echo REDIRECT-ONE']);
    script(root, 'streams.cmd', [
        'run16 --id=' + process.pid + ' cmd /d /c first.cmd > redirect.txt',
        'run16 --id=' + process.pid + ' cmd /d /c echo APPEND-TWO >> redirect.txt',
        'run16 --id=' + process.pid + ' cmd /d /c echo PIPE-THREE | findstr PIPE-THREE > pipe.txt',
        'exit /b 23'
    ]);
    const redirectedAt = Date.now();
    const streams = await runConsole(observer, [path.join(env.SystemRoot, 'System32', 'cmd.exe'), root,
        '-', '/d', '/c', 'streams.cmd', '--observation-timeout-ms', '35000'],
        { cwd: root, env, timeout: 55000 });
    console.log('CMD streams ms', Date.now() - redirectedAt);
    assert.equal(streams.exit, 0, streams.stderr);
    assert.match(streams.stdout, /^exit=0x00000017\r?$/m);
    const redirected = read(path.join(root, 'redirect.txt'));
    assert.match(redirected, /REDIRECT-ONE\s+APPEND-TWO/);
    assert.equal(read(path.join(root, 'pipe.txt')).trim(), 'PIPE-THREE');
    assert.match(redirected, /Microsoft Windows \[Version/);
}

async function runNative(root, bin, observer, retire, monitor) {
    const launcher = path.join(bin, 'run16.exe');
    const env = shellEnvironment(bin);
    const banner = verifiedGuestCommandBanner(path.join(bin, 'COMMAND.COM'));
    script(root, 'm.cmd', [
        'if "%PROCESSOR_ARCHITECTURE%"=="AMD64" goto wide',
        'call outer.cmd', 'if not "%errorlevel%"=="23" exit /b 92', 'goto memory',
        ':wide', 'call wide.cmd', 'if errorlevel 1 exit /b 93',
        'call "' + path.join(repo, 'test/integration/native-console/native-console-nested.cmd') + '" "' + launcher + '"',
        'if not "%errorlevel%"=="23" exit /b 91',
        ':memory',
        'echo before-%PROCESSOR_ARCHITECTURE%',
        'mem.exe',
        'if errorlevel 1 exit /b 1',
        'echo after-%PROCESSOR_ARCHITECTURE%',
        'exit /b 37'
    ]);
    for (const [folder, arch] of [['SysWOW64', 'x86'], ['System32', 'AMD64']]) {
        if (arch === 'AMD64') await retire();
        const begin = Date.now();
        const interactive = arch === 'AMD64';
        const args = interactive ? ['/k', '--observe-console-input-text',
            'm\recho status=%errorlevel%\rcommand.com\rcd\rexit\recho resumed\rrun16 cmd.exe /d\recho INNER-OK\rexit /b 37\recho OUTER=%errorlevel%\rexit /b 37\r',
            '--observe-console-line-delay-ms', '1'] : ['/c', 'm.cmd'];
        const run = signal => runConsole(observer, [launcher, root, '-', '--wait',
            path.join(env.SystemRoot, folder, 'cmd.exe'), '/d', ...args,
            '--observation-timeout-ms', '20000'],
            { cwd: root, env: interactive ? { ...env, ...privateDesktop, MVDM_OBSERVER_MILESTONE_INPUT: '1',
                MVDM_OBSERVER_WINDOW_INPUT: '1' } : env,
                timeout: 55000, signal });
        const result = await observeCmd(root, bin, observer, monitor, run, interactive);
        const screen = result.snapshots[interactive ? 'line-01' : 'final'].text;
        assert.equal(result.exit, 0, screen);
        assert.match(result.stdout, /^exit=0x0*25\b/im, screen);
        assert.match(screen, new RegExp('before-' + arch + '[^]*bytes total[^]*after-' + arch, 'i'));
        if (!interactive) assert.match(screen, /TREE-leaf-OK[^]*TREE-inner-OK[^]*TREE-outer-OK/);
        if (interactive) {
            assert.match(result.stdout, /^window-key-message-count=[1-9]\d* window-enter-count=11\b/m);
            const snapshot = n => result.snapshots['line-' + String(n).padStart(2, '0')].text.replace(/^\[\d+\] ?/gm, '');
            assert.match(screen, /INNER-NATIVE-RETURNED/);
            assert.match(snapshot(2), />echo status=%errorlevel%\s+status=37\b/i);
            assert.match(snapshot(8), />echo INNER-OK\s+INNER-OK\b/i);
            assert.match(snapshot(10), />echo OUTER=%errorlevel%\s+OUTER=37\b/i);
            assert(snapshot(3).includes(banner), snapshot(3));
            assert(snapshot(4).split(/\r?\n/).some(line => line.trimEnd().toLowerCase() === root.toLowerCase()), snapshot(4));
            assert.match(snapshot(6), />exit\s+.*>echo resumed\s+resumed\s+.*>\s*$/i);
            assert.match(result.stdout, /^scripted-console-input=delivered\b/m);
        }
        console.log('CMD session', arch, 'ms', Date.now() - begin);
    }
}
