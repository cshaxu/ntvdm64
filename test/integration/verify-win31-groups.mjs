import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { freshEvidence, hashFile, runOwned, writeJson } from '../support/fixture-process.mjs';

export async function verifyWin31Groups(install, tool, report, timeout) {
    const source = fs.realpathSync(install), grp = fs.realpathSync(tool);
    const out = freshEvidence('BuildRoot', ['--build-root', report]);
    const start = performance.now();
    let main;
    const profile = fs.readFileSync(path.join(source, 'PROGMAN.INI'));
    const text = new TextDecoder('windows-1252').decode(profile);
    const section = /^\s*\[groups\]\s*\r?\n([\s\S]*?)(?=^\s*\[|(?![\s\S]))/im.exec(text);
    const entries = [...(section?.[1] ?? '').matchAll(/^\s*group\d+\s*=\s*([^\r\n]+)/gim)];
    assert(entries.length, 'PROGMAN.INI has no program group entries');
    for (const [index, [, entry]] of entries.entries()) {
        const name = entry.trim().replace(/^"+|"+$/g, '');
        // Resolve the installed DOS C: inside the mapped copy, never on the host.
        const local = /^C:\\WINDOWS\\([^\\/:]+\.grp)$/i.exec(name);
        assert(local || !/^C:/i.test(name), 'Unexpected DOS group path: ' + name);
        const file = local ? path.join(source, local[1]) : path.resolve(source, name);
        assert.equal(path.dirname(fs.realpathSync(file)).toLowerCase(), source.toLowerCase(), 'Group outside the owned installation');
        assert.equal(path.extname(file).toLowerCase(), '.grp', 'Invalid program group file');
        assert(fs.statSync(file).isFile(), 'Missing group file: ' + name);
        const stdout = path.join(out, 'group-' + index + '.txt');
        const left = timeout - Math.floor(performance.now() - start);
        assert(left > 0, 'Program Manager group deadline');
        const result = await runOwned(grp, ['show', file], { stdout, stderr: stdout + '.err', timeout: Math.min(15000, left) });
        assert.equal(result.exit, 0, name);
        if (path.basename(file).toUpperCase() === 'MAIN.GRP') main = fs.readFileSync(stdout, 'utf8');
    }
    assert(main, 'Missing MAIN.GRP in installed profile');
    const programs = [...main.matchAll(/^ITEM[1-9]\d*=([^\r\n]+)/gm)].map(row => path.basename(row[1]).toUpperCase());
    assert.equal(programs.filter(name => name === 'WINFILE.EXE').length, 1, 'Expected one WINFILE.EXE item');
    writeJson(path.join(out, 'result.json'), { toolSha256: hashFile(grp), groups: entries.length });
}
