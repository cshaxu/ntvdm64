import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { cmdLine, runOwned } from '../../../support/fixture-process.mjs';

export const profileIni = '[boot]\r\nmouse.drv=mouse.drv\r\n\r\n[386Enh]\r\ndevice=*vmd\r\n; unrelated comment\r\ndevice=other.386\r\n[other]\r\nkeep=value\r\n';
export const normalizeIni = text => text.replaceAll('\r\n', '\n');
export const readText = file => fs.readFileSync(file, 'utf8');

export function assertAbsent(base, names) {
    for (const name of names) assert(!fs.existsSync(path.join(base, name)), 'Unexpected artifact: ' + name);
}

export function profileFixture(dir, bin, environment = {}) {
    const launches = path.join(bin, 'calls.txt');
    const env = { ...process.env, PATH: bin + ';' + process.env.PATH, TEMP: dir, TMP: dir,
        NTVDM_SETUP_TEST_NO_PAUSE: '1', ...environment };
    const results = [];
    const count = () => fs.existsSync(launches) ? readText(launches).trim().split(/\r?\n/).length : 0;

    function shim(exitCode) {
        fs.writeFileSync(path.join(bin, 'run16.cmd'), [
            '@echo off', 'if not "%TEMP%"=="%TMP%" exit /b 81',
            'if not exist "%TEMP%\\" exit /b 82', '>>"%~dp0calls.txt" echo %~1',
            '>>"%~dp0temp.txt" echo %TEMP%', '>>"%~dp0path.txt" set PATH', 'exit /b ' + exitCode, ''
        ].join('\r\n'));
    }

    async function run(name, image, args = [], input = '', expected = 0) {
        const stdin = path.join(dir, name + '.in');
        const stdout = path.join(dir, name + '.out');
        fs.writeFileSync(stdin, input, { flag: 'wx' });
        const cmd = /\.cmd$/i.test(image);
        const result = await runOwned(cmd ? process.env.ComSpec || 'cmd.exe' : image,
            cmd ? ['/d', '/v:off', '/s', '/c', cmdLine(image, args)] : args,
            { cwd: dir, env, stdin, stdout, windowsVerbatimArguments: cmd, timeout: 30000 });
        const text = readText(stdout);
        assert.equal(result.exit, expected, name + ': ' + text);
        results.push({ name, exit: result.exit });
        return text;
    }
    return { run, shim, count, launches, results };
}
