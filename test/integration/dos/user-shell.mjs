import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { runOwned, writeJson } from '../../support/fixture-process.mjs';
import { verifiedGuestCommandBanner } from '../../support/guest-archive.mjs';
import { privateDesktop } from '../../support/integration-process.mjs';
const read = file => fs.readFileSync(file, 'utf8').replace(/^\uFEFF/, '');

export async function runShellSession(root, bin, observer, out, retire) {
    fs.mkdirSync(out);
    const banner = verifiedGuestCommandBanner(path.join(bin, 'COMMAND.COM'));
    const starts = [];
    // The same report task has a match on Console and an empty selection on Window.
    const batch = (name, lines) => fs.writeFileSync(path.join(root, name + '.bat'),
        ['@echo off', ...lines, ''].join('\r\n'), { flag: 'wx' });
    batch('report', [
        'call select.bat %1 %2',
        'if errorlevel 2 goto end',
        'if errorlevel 1 goto empty',
        '>>%1.out echo matched',
        'goto end',
        ':empty',
        '>>%1.out echo empty',
        ':end'
    ]);
    batch('select', ['echo %1 %project%|find "%2" >%1.out']);
    async function session(surface, commands, status) {
        const report = path.join(out, surface + '.txt');
        const env = Object.fromEntries(Object.entries(process.env).filter(([key]) => !/^MVDM_OBSERVER_/i.test(key)));
        env.PATH = bin + ';' + path.join(env.SystemRoot, 'System32');
        env.PROJECT = 'DOSWORK';
        env.MVDM_OBSERVER_MILESTONE_INPUT = '1';
        if (surface === 'window') Object.assign(env, privateDesktop, { MVDM_OBSERVER_WINDOW_INPUT: '1' });
        const document = surface + '.txt';
        const file = path.join(root, document);
        fs.writeFileSync(file, 'original\r\n', { flag: 'wx' });
        commands.push('report ' + surface + (surface === 'console' ? ' sole' : ' pane'));
        const begin = Date.now();
        const result = await runOwned(observer, [path.join(bin, 'run16.exe'), root, report, 'COMMAND.COM',
            '--observe-console-input-text', [...commands, ''].join('\r'), '--edit-document', document,
            '--observation-timeout-ms', '20000'],
            { cwd: root, env, timeout: 55000, stdout: report + '.out', stderr: report + '.err' });
        assert.equal(result.exit, 0, surface + ' ' + read(report + '.err').slice(-2000));
        assert.equal(read(file), 'notesoriginal\r\n', read(report + '.err').slice(-2200));
        assert.equal(read(path.join(root, surface + '.out')),
            surface === 'console' ? 'console DOSWORK\r\nmatched\r\n' : 'empty\r\n');
        const final = read(report + '.console.txt');
        assert.match(final, /bytes total/i);
        assert.match(final, />exit\b/i);
        const receipt = read(report);
        assert.match(receipt, /^result=exited\r?$/m);
        assert.match(receipt, /^scripted-console-input=delivered\b/m);
        assert.equal(Number(/^exit=(0x[0-9a-f]+)/im.exec(receipt)?.[1]), status);
        const keys = /^window-key-message-count=(\d+) window-enter-count=(\d+)/m.exec(receipt);
        assert.equal(Number(keys[1]) > 0, surface === 'window');
        assert.equal(Number(keys[2]), surface === 'window' ? commands.length + 4 : 0);
        assert.match(receipt, /^window-key-failure=none error=0 /m);
        starts.push({ surface, root, begin, ms: Date.now() - begin, pid: Number(/^pid=(\d+)/m.exec(receipt)[1]) });
        writeJson(path.join(out, 'starts.json'), starts);
        console.log('COMMAND session', JSON.stringify(starts.at(-1)));
        const screen = read(report + '.shell.console.txt').replace(/^\[\d+\] ?/gm, '').replace(/\r/g, '');
        assert(screen.includes(banner));
        return screen;
    }

    const consoleText = await session('console', ['cd', 'echo %project%', 'command', 'exit'], 1);
    assert(consoleText.split('\n').some(line => line.trimEnd().toLowerCase() === root.toLowerCase()));
    assert.match(consoleText, />echo %project%\s+DOSWORK\s+.*>command\b/i);
    assert.equal(consoleText.split(banner).length, 3);
    assert.equal(consoleText.match(/>exit\b/gi)?.length, 1);
    await retire();
    const windowText = await session('window', ['missing', 'ver'], 1);
    assert.match(windowText, />missing\s+'missing' is not recognized as an internal or external command[^]*>ver\s+Microsoft Windows \[Version/i);
    assert.equal(windowText.match(/is not recognized/gi)?.length, 1);
}
