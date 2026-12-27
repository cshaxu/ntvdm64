import { checkedPath } from '../../support/output-path.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';

export async function verifyPolicy(cwd, bin, observe, prepare, observer) {
    checkedPath(cwd);
    checkedPath(bin);
    const config = path.join(bin, 'CONFIG.NT');
    const saved = path.join(cwd, 'SAVED.NT');
    assert.equal(path.dirname(cwd), path.dirname(bin));
    assert(fs.lstatSync(config).isFile() && !fs.existsSync(saved));
    const original = fs.readFileSync(config);
    // Query the lower DOS before takeover. BP=SI=0, INT 21h AX=5307h,
    // INT 21h AH=4Ch with AL=40+policy. Carry fails with 255.
    fs.writeFileSync(path.join(cwd, 'POLICY.COM'),
        Buffer.from('31ed31f6b80753cd2172040428eb02b0ffb44ccd21', 'hex'), { flag: 'wx' });

    async function check(deny) {
        const name = deny ? 'deny' : 'allow';
        await observe(name + '-ntdos', ['POLICY.COM'], deny ? 41 : 40);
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
