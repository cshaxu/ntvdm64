import { checkedPath } from '../../support/output-path.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { repo } from '../../support/fixture-process.mjs';

export async function verifyPolicy(cwd, bin, observe, prepare, observer, drive) {
    checkedPath(cwd);
    checkedPath(bin);
    const config = path.join(bin, 'CONFIG.NT');
    const saved = path.join(cwd, 'SAVED.NT');
    assert.equal(path.dirname(cwd), path.dirname(bin));
    assert(fs.lstatSync(config).isFile() && !fs.existsSync(saved));
    const original = fs.readFileSync(config);
    fs.copyFileSync(path.join(repo, 'assets/test/POLICY.COM'), path.join(cwd, 'POLICY.COM'), fs.constants.COPYFILE_EXCL);
    fs.copyFileSync(path.join(repo, 'assets/test/ZERO.COM'), path.join(cwd, 'ZERO.COM'), fs.constants.COPYFILE_EXCL);

    async function check(deny) {
        const name = deny ? 'deny' : 'allow';
        if (deny) await observe(name + '-ntdos', ['POLICY.COM'], 41);
        else {
            // Invalid arguments fail before admission. Use the same real
            // COMMAND to verify the lower policy, missing path and child PSP.
            const child = path.join(cwd, 'CHILD.BAT');
            fs.writeFileSync(child, ['@echo off',
                'POLICY.COM', 'if errorlevel 41 goto done', 'if not errorlevel 40 goto done',
                'VDMBOOT.COM', 'if errorlevel 8 goto done', 'if not errorlevel 7 goto done',
                'VDMBOOT.COM ' + drive, 'if errorlevel 33 goto done',
                'if errorlevel 32 echo REFUSED>CHILD.TXT', ':done', 'ZERO.COM', ''
            ].join('\r\n'), { flag: 'wx' });
            await observe('nested', ['COMMAND.COM', '/c', child], 0);
            assert.equal(fs.readFileSync(path.join(cwd, 'CHILD.TXT'), 'ascii').trim(), 'REFUSED');
        }
        const dir = path.join(cwd, name.toUpperCase());
        const receipt = path.join(cwd, name.toUpperCase() + '.OUT');
        assert(!fs.existsSync(receipt));
        await prepare(dir);
        fs.copyFileSync(path.join(path.dirname(observer), 'mixed-batch-cui.exe'),
            path.join(dir, 'PTEST.EXE'), fs.constants.COPYFILE_EXCL);
        fs.writeFileSync(path.join(dir, 'CONFIG.SYS'), 'SWITCHES=/F\r\nLASTDRIVE=E\r\nFILES=16\r\nBUFFERS=10\r\n', { flag: 'wx' });
        fs.writeFileSync(path.join(dir, 'AUTOEXEC.BAT'), [
            '@echo off', 'C:\\PTEST.EXE ' + receipt + ' POLICY 37',
            'if errorlevel 38 goto other', 'if errorlevel 37 goto native',
            ':other', 'echo DOS>C:\\STATE.TXT', 'goto done',
            ':native', 'echo NATIVE>C:\\STATE.TXT', ':done', 'C:\\END.COM', ''
        ].join('\r\n'), { flag: 'wx' });
        await observe(name + '-boot', ['VDMBOOT.COM', dir], 0);
        assert.equal(fs.readFileSync(path.join(dir, 'STATE.TXT'), 'ascii').trim(), deny ? 'DOS' : 'NATIVE');
        if (deny) assert(!fs.existsSync(receipt), 'Native execution escaped DOSONLY');
        else assert.equal(fs.readFileSync(receipt, 'ascii'), 'POLICY|bits=64|arg=|hook=1\r\n');
    }

    await check(false);
    // Preserve the original file object even when the package uses hard links.
    fs.renameSync(config, saved);
    try {
        fs.writeFileSync(config, Buffer.concat([original, Buffer.from('\r\nDOSONLY\r\n')]), { flag: 'wx' });
        await check(true);
    } finally {
        fs.renameSync(saved, config);
    }
    assert.deepEqual(fs.readFileSync(config), original);
}
