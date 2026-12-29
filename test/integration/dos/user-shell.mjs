import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { setTimeout as delay } from 'node:timers/promises';
import { exactWorker, withPhysicalRuntimeStage } from '../observation/runtime-package.mjs';
import { fixtureOptions, repo, runOwned, writeJson } from '../../support/fixture-process.mjs';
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

export async function runPair(root, bin, observer, out) {
    const start = Date.now();
    const left = path.join(out, 'left.txt'), right = path.join(out, 'right.txt');
    const stop = new AbortController();
    let first;
    async function shell(name, report, peer) {
        const directory = path.join(root, name);
        fs.mkdirSync(directory);
        const env = shellEnvironment(bin);
        env.MVDM_OBSERVER_MILESTONE_INPUT = '1';
        if (peer) env.MVDM_OBSERVER_PEER_REPORT = peer;
        const result = await runOwned(observer, [path.join(bin, 'run16.exe'), root, report, 'COMMAND.COM',
            '--observe-console-input-text', 'cd ' + name + '\rcd\rexit\r',
            '--observation-timeout-ms', '30000', '--observe-run16-id', String(peer ? process.pid : first)],
            { cwd: root, env, timeout: 45000, stdout: report + '.out', stderr: report + '.err',
                signal: stop.signal, onSpawn(pid) { if (peer) first = pid; } });
        const text = read(report);
        assert.equal(result.exit, 0, text.slice(-800));
        assert.match(text, /^result=exited\r?$/m);
        assert.match(text, /^scripted-console-input=delivered\b/m);
        const screen = read(report + '.console.txt').replace(/^\[\d+\] ?/gm, '');
        assert(screen.split(/\r?\n/).some(line => line.trimEnd().toLowerCase() === directory.toLowerCase()), screen);
        return Number(/^pid=(\d+)/m.exec(text)[1]);
    }
    const a = shell('left', left, right);
    const b = (async () => {
        while (!first || !fs.existsSync(left + '.line-01.console.txt')) await delay(25, undefined, { signal: stop.signal });
        return shell('right', right);
    })();
    try {
        const [one, two] = await Promise.all([a, b]);
        assert.notEqual(one, two);
        console.log('DOS pair', one, two, Date.now() - start);
    } finally {
        stop.abort();
        await Promise.allSettled([a, b]);
    }
}

export async function runRecovery(root, bin, observer, out) {
    const start = Date.now();
    const env = shellEnvironment(bin);
    const launch = (report, input, options) => runOwned(observer, [path.join(bin, 'run16.exe'),
        root, report, 'COMMAND.COM', '--observe-console-input-text', input, '--observation-timeout-ms', '20000'],
        { cwd: root, env: { ...env, ...options }, timeout: 45000, stdout: report + '.out', stderr: report + '.err' });
    const closed = path.join(out, 'closed.txt');
    const stopped = await launch(closed, 'exit\r', { ...privateDesktop, MVDM_OBSERVER_CLOSE_CONSOLE: '1' });
    assert.equal(stopped.exit >>> 0, 0xc000013a, read(closed + '.err'));
    const banner = verifiedGuestCommandBanner(path.join(bin, 'COMMAND.COM'));
    assert(read(closed + '.pre-input-console.txt.console.txt').includes(banner));
    const next = path.join(out, 'reopened.txt');
    const reopened = await launch(next, 'cd\rexit\r', { MVDM_OBSERVER_MILESTONE_INPUT: '1' });
    assert.equal(reopened.exit, 0, read(next + '.err'));
    const screen = read(next + '.console.txt').replace(/^\[\d+\] ?/gm, '');
    assert.match(read(next), /^result=exited\r?$/m, screen);
    assert.match(screen, />cd\s+.*\s+.*>exit/i);
    assert(screen.split(/\r?\n/).some(line => line.trimEnd().toLowerCase() === root.toLowerCase()), screen);
    console.log('DOS recovery', Date.now() - start);
}

if (import.meta.main) {
    const { PackageRoot, Observer, OutputRoot, Surface } = fixtureOptions(['PackageRoot', 'Observer', 'OutputRoot', 'Surface']);
    assert(['window', 'console'].includes(Surface));
    await withPhysicalRuntimeStage(PackageRoot, Observer,
        (root, bin) => runShellSession(root, bin, Observer, OutputRoot, Surface),
        { retireOwnedUsers: true });
}

async function runShellSession(root, bin, observer, out, surface) {
    fs.mkdirSync(out);
    const banner = verifiedGuestCommandBanner(path.join(bin, 'COMMAND.COM'));
    const launcher = path.join(bin, 'run16.exe');
    for (const file of surface === 'window' ? ['MATCH.COM', 'PAGES.COM'] : ['WKSTA.COM'])
        fs.copyFileSync(path.join(repo, 'assets/test', file), path.join(root, file));
    const env = shellEnvironment(bin);
    env.PROJECT = 'DOSWORK';
    // The same report task has a match on Console and an empty selection on Window.
    // Exercise a binary stream containing EOF and NUL across a 64 KiB boundary.
    const source = Buffer.alloc(65539);
    for (let i = 0; i < source.length; i++) source[i] = i & 255;
    fs.writeFileSync(path.join(root, 'input.dat'), source, { flag: 'wx' });
    const search = path.join(root, 'lookup');
    script(root, 'report.bat', [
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
    async function session(commands) {
        const report = path.join(out, surface + '.txt');
        const input = { ...env, MVDM_OBSERVER_MILESTONE_INPUT: '1' };
        if (surface === 'window') Object.assign(input, privateDesktop, { MVDM_OBSERVER_WINDOW_INPUT: '1' });
        else {
            // DOS/4GW's runtime cannot copy a full developer shell environment (R6009).
            for (const key of Object.keys(input))
                if (!/^(SystemRoot|WINDIR|COMSPEC|TEMP|TMP|PROJECT|MVDM_OBSERVER_MILESTONE_INPUT)$/i.test(key))
                    delete input[key];
            input.PATH = search + ';' + env.PATH;
        }
        const document = surface + '.txt';
        const file = path.join(root, document);
        fs.writeFileSync(file, 'original\r\n', { flag: 'wx' });
        commands.push('report ' + surface + (surface === 'console' ? ' sole' : ' pane'));
        commands.push('send ' + surface);
        if (surface === 'window') commands.push('command /c locale.bat', 'pages');
        const begin = Date.now();
        const controller = new AbortController();
        const { signal } = controller;
        const guest = runOwned(observer, [launcher, root, report, surface === 'window' ? 'pages.pif' : 'COMMAND.COM',
            '--observe-console-input-text', [...commands, ''].join('\r'), '--edit-document', document,
            '--observation-timeout-ms', '20000'],
            { cwd: root, env: input, timeout: 55000, stdout: report + '.out', stderr: report + '.err', signal });
        async function sound() {
            if (surface !== 'window') return;
            while (!fs.existsSync(report + '.line-01.console.txt')) await delay(25, undefined, { signal });
            const { pid } = exactWorker(observer, bin);
            const log = report + '.sound';
            const audio = await runOwned(path.join(path.dirname(observer), 'audio-output-observer.exe'),
                [log + '.ready', String(pid)], { stdout: log, stderr: log + '.err', timeout: 70000, signal });
            assert.equal(audio.exit, 0, read(log).slice(-600));
            assert.match(read(log), /result=PASS .*tones=2/);
        }
        const audio = sound();
        try {
            await Promise.all([guest.then(result => {
                assert.equal(result.exit, 0, surface + ' ' + read(report + '.err').slice(-2000));
                const receipt = read(report);
                assert.match(receipt, /^scripted-console-input=delivered\b/m,
                    ['.game', '.err', '.sound', '.console.txt'].filter(suffix => fs.existsSync(report + suffix))
                        .map(suffix => read(report + suffix).slice(-2300)).join('\n') + receipt.slice(-720));
            }), audio]);
        } finally {
            controller.abort();
            await Promise.allSettled([guest, audio]);
        }
        assert.equal(read(file), 'notesoriginal\r\n', read(report + '.err').slice(-2200));
        assert.equal(read(path.join(root, surface + '.out')),
            surface === 'console' ? 'console DOSWORK\r\nmatched\r\n' : 'empty\r\n');
        const final = read(report + '.console.txt');
        assert.match(final, /bytes total/i);
        assert.match(final, />exit\b/i);
        assert.equal(read(path.join(root, surface + '.win')), 'DOSWORK\r\nreturned\r\n');
        const receipt = read(report);
        assert.match(receipt, /^result=exited\r?$/m);
        assert.equal(Number(/^exit=(0x[0-9a-f]+)/im.exec(receipt)?.[1]), 1);
        const keys = /^window-key-message-count=(\d+) window-enter-count=(\d+)/m.exec(receipt);
        assert.equal(Number(keys[1]) > 0, surface === 'window');
        assert.equal(Number(keys[2]), surface === 'window' ? commands.length + 5 : 0);
        assert.match(receipt, /^window-key-failure=none error=0 /m);
        const start = { surface, root, begin, ms: Date.now() - begin, pid: Number(/^pid=(\d+)/m.exec(receipt)[1]) };
        writeJson(path.join(out, 'starts.json'), [start]);
        console.log('COMMAND session', JSON.stringify(start));
        const screen = read(report + (surface === 'console' ? '.line-04.console.txt' : '.shell.console.txt')).replace(/^\[\d+\] ?/gm, '').replace(/\r/g, '');
        assert(screen.includes(banner));
        return screen;
    }

    if (surface === 'console') {
        fs.mkdirSync(search);
        fs.copyFileSync(path.join(repo, 'assets/test/EXIT37.COM'), path.join(search, 'pick.com'));
        fs.copyFileSync(path.join(bin, 'MEM.EXE'), path.join(search, 'pick.exe'));
        script(root, 'lookup/pick.bat', ['echo batch>>picked.txt']);
        const extender = process.env.NTVDM_DOS4GW_ROOT || 'O:/assets/nesticle';
        for (const image of ['DOS4GW.EXE', 'NESTICLE.EXE'])
            fs.copyFileSync(path.join(extender, image), path.join(root, image));
        script(root, 'files.bat', [
            'wksta.com >network.txt', 'if errorlevel 1 goto end',
            'dos4gw.exe NESTICLE.EXE -h >options.txt',
            'md work', 'cd work', 'copy /b ..\\input.dat raw.dat >nul',
            'dir /b *.dat >..\\first.lst', 'ren raw.dat final.dat',
            'dir /b *.dat >..\\last.lst', 'copy /b final.dat ..\\copy.dat >nul',
            'del final.dat', 'cd ..', 'rd work',
            'pick', 'if errorlevel 38 goto end', 'if not errorlevel 37 goto end',
            'echo com>picked.txt', 'del lookup\\pick.com',
            'pick >picked.mem', 'del lookup\\pick.exe', 'pick', ':end'
        ]);
        const consoleText = await session(['cd', 'echo %project%', 'command', 'exit', 'command /c files.bat']);
        assert.equal(read(path.join(root, 'first.lst')).toLowerCase(), 'raw.dat\r\n');
        assert.equal(read(path.join(root, 'last.lst')).toLowerCase(), 'final.dat\r\n');
        assert(fs.readFileSync(path.join(root, 'copy.dat')).equals(source), 'Binary COPY changed the data');
        assert(!fs.existsSync(path.join(root, 'work')));
        assert.equal(read(path.join(root, 'picked.txt')), 'com\r\nbatch\r\n');
        assert.match(read(path.join(root, 'picked.mem')), /bytes total/i);
        assert(consoleText.split('\n').some(line => line.trimEnd().toLowerCase() === root.toLowerCase()));
        const streams = read(path.join(out, 'console.txt.shell.console.txt')).replace(/^\[\d+\] ?/gm, '');
        assert.equal(read(path.join(root, 'network.txt')), 'LAN Manager 2.1\r\n');
        assert.match(read(path.join(root, 'options.txt')), /disablelfn/i, streams);
        assert.match(streams, /report started\s+no rows\s+reading input\s+report ended/i);
        assert.match(consoleText, />echo %project%\s+DOSWORK\s+.*>command\b/i);
        assert.equal(consoleText.split(banner).length, 3);
        assert.equal(consoleText.match(/>exit\b/gi)?.length, 1);
        return;
    }
    const profile = path.join(root, 'pages.pif');
    const startup = path.join(root, 'pages.nt');
    fs.copyFileSync(path.join(bin, 'AUTOEXEC.NT'), startup);
    fs.appendFileSync(startup, '\r\n%SystemRoot%\\system32\\kb16.com US,437,%SystemRoot%\\system32\\keyboard.sys\r\n' +
        '%SystemRoot%\\system32\\nlsfunc.exe %SystemRoot%\\system32\\country.sys\r\n');
    fs.copyFileSync(path.join(repo, 'assets/release/NLSSET.COM'), path.join(root, 'NLSSET.COM'));
    fs.copyFileSync(path.join(repo, 'assets/test/DBCS.COM'), path.join(root, 'DBCS.COM'));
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
    const windowText = await session(['missing', 'ver']);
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

export async function runNative(root, bin, observer, out, retire) {
    const launcher = path.join(bin, 'run16.exe');
    const env = shellEnvironment(bin);
    const banner = verifiedGuestCommandBanner(path.join(bin, 'COMMAND.COM'));
    script(root, 'memory.cmd', [
        'echo before-%PROCESSOR_ARCHITECTURE%',
        'mem.exe',
        'if errorlevel 1 exit /b 1',
        'echo after-%PROCESSOR_ARCHITECTURE%',
        'exit /b 37'
    ]);
    for (const [folder, arch] of [['SysWOW64', 'x86'], ['System32', 'AMD64']]) {
        await retire();
        const report = path.join(out, arch + '.txt');
        const begin = Date.now();
        const interactive = arch === 'AMD64';
        const args = interactive ? ['/k', '--observe-console-input-text',
            'memory.cmd\recho status=%errorlevel%\rcommand.com\rcd\rexit\recho resumed\rexit /b 37\r',
            '--observe-console-line-delay-ms', '1'] : ['/c', 'memory.cmd'];
        const result = await runOwned(observer, [launcher, root, report, '--wait',
            path.join(env.SystemRoot, folder, 'cmd.exe'), '/d', ...args,
            '--observation-timeout-ms', '20000'],
            { cwd: root, env: interactive ? { ...env, ...privateDesktop, MVDM_OBSERVER_MILESTONE_INPUT: '1',
                MVDM_OBSERVER_WINDOW_INPUT: '1' } : env,
                timeout: 55000, stdout: report + '.out', stderr: report + '.err' });
        const screen = read(report + (interactive ? '.line-01.console.txt' : '.console.txt'));
        assert.equal(result.exit, 0, screen);
        assert.match(read(report), /^exit=0x0*25\b/im, screen);
        assert.match(screen, new RegExp('before-' + arch + '[^]*bytes total[^]*after-' + arch, 'i'));
        if (interactive) {
            assert.match(read(report), /^window-key-message-count=[1-9]\d* window-enter-count=7\b/m);
            const snapshot = n => read(report + '.line-0' + n + '.console.txt').replace(/^\[\d+\] ?/gm, '');
            assert.match(snapshot(2), />echo status=%errorlevel%\s+status=37\b/i);
            assert(snapshot(3).includes(banner), snapshot(3));
            assert(snapshot(4).split(/\r?\n/).some(line => line.trimEnd().toLowerCase() === root.toLowerCase()), snapshot(4));
            assert.match(snapshot(6), />exit\s+.*>echo resumed\s+resumed\s+.*>\s*$/i);
            assert.match(read(report), /^scripted-console-input=delivered\b/m);
        }
        console.log('CMD session', arch, Date.now() - begin);
    }
}
