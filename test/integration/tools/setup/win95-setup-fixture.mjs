import { bitmap } from '../../../addon/tools-exe/winlogo/fixture.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { cmdLine, repo, runOwned } from '../../../support/fixture-process.mjs';

export async function withShortSetupStage(run) {
    const scratch = fs.realpathSync('O:/tmp');
    const stage = fs.mkdtempSync(path.join(scratch, 'p'));
    try {
        return await run(stage);
    } finally {
        assert.equal(path.dirname(fs.realpathSync(stage)).toLowerCase(), scratch.toLowerCase(), 'Stage outside O:/tmp');
        fs.rmSync(stage, { recursive: true });
    }
}

export function runSetupCommand(setup, args, { out, name, cwd, env, stdin }) {
    return runOwned(process.env.ComSpec || 'cmd.exe', ['/d', '/v:off', '/s', '/c', cmdLine(setup, args)], {
        cwd, env, stdin, timeout: 30000, windowsVerbatimArguments: true,
        stdout: path.join(out, name + '.log'), stderr: path.join(out, name + '.err')
    });
}

// Exercise the normal Setup entry with an owned launcher, never a product test mode.
export async function createSetupMedia(stage, out, payload = path.join(repo, 'assets/release'), scripts = path.join(repo, 'tools/win95-setup')) {
    const media = fs.mkdtempSync(path.join(stage, 'm'));
    const patch = path.join(media, 'PATCH'), bin = path.join(media, 'bin');
    fs.mkdirSync(patch); fs.mkdirSync(bin);
    fs.writeFileSync(path.join(patch, 'LOGO.SYS'), bitmap(2));
    for (const name of ['HASH.EXE', 'PIF.EXE', 'INI.EXE', 'LOCALE.EXE', 'NLSSET.COM', 'FATCMP95.SYS', 'FATCMP95.DLL', 'compat95.sys', 'KRNLEXEC.SYS',
        'INSIGNIA.386', 'MLTITASK.386', 'rmmcmp95.386', 'ioscmp95.386', 'pdbcmp95.386', 'lfncmp95.386', 'LFNCMP95.DLL', 'tmrcmp98.386', 'TMRCMP98.DLL']) {
        if (fs.existsSync(path.join(payload, name))) fs.copyFileSync(path.join(payload, name), path.join(patch, name));
    }
    for (const name of ['SETUP.CMD', 'WIN.CMD']) fs.copyFileSync(path.join(scripts, name), path.join(patch, name));
    fs.copyFileSync(path.join(repo, 'tools/common/DRVCFG.CMD'), path.join(patch, 'DRVCFG.CMD'));
    for (const file of [path.join(media, 'SETUP.EXE'), path.join(bin, 'FORCEDOS.EXE')]) fs.writeFileSync(file, 'presence-only fixture');
    const shim = path.join(bin, 'shim.cs');
    fs.writeFileSync(shim, 'class SetupFixture { static int Main(string[] args) { return args.Length == 3 && args[0] == "--wait" ? 233 : 64; } }');
    const compiler = await runOwned(path.join(process.env.SystemRoot, 'Microsoft.NET/Framework64/v4.0.30319/csc.exe'),
        ['/nologo', '/target:exe', '/out:' + path.join(bin, 'run16.exe'), shim],
        {timeout: 30000, stdout: path.join(out, path.basename(media) + '-compile.log')});
    assert.equal(compiler.exit, 0, 'Setup fixture compile failed');
    return {media, patch, bin, setup: path.join(patch, 'SETUP.CMD'), env: {...process.env, PATH: bin + ';' + process.env.PATH}};
}
