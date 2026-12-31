import assert from 'node:assert/strict';
import { readFileSync as read } from 'node:fs';
import path from 'node:path';
import { shellLinkPrefix } from '../../support/addon-format-evidence.mjs';
import { freshEvidence } from '../../support/fixture-process.mjs';
import { execFile } from '../../support/integration-process.mjs';

export async function verifyLinks(bin, out) {
    const target = path.join(freshEvidence('Out', ['--out', out]), 'TEST.LNK');
    async function tool(name, ...args) {
        const { stdout } = await execFile(path.join(bin, name + '.exe'), args, { timeout: 60000, encoding: 'buffer' });
        return stdout;
    }
    await tool('lnk', 'create', target, '--target', 'C:\\OTHER\\APP.EXE', '--directory', 'C:\\ÄLD\\DIR',
        '--icon', 'C:\\ÄLDish\\ICON.ICO', '--description', 'preserve', '--arguments', 'argument');
    const before = read(target);
    await tool('winpath', 'relocate-file', target, 'C:\\äld', 'D:\\NEW');
    const shown = (await tool('lnk', 'show', target)).toString('utf8').split(/\r?\n/);
    for (const field of ['TARGET=C:\\OTHER\\APP.EXE', 'DIRECTORY=D:\\NEW\\DIR',
        'ICON=C:\\ÄLDish\\ICON.ICO', 'DESCRIPTION=preserve', 'ARGUMENTS=argument']) assert(shown.includes(field), field);
    const after = read(target);
    assert.deepEqual(shellLinkPrefix(after), shellLinkPrefix(before));
    await tool('winpath', 'relocate-file', target, 'Z:\\NOTFOUND', 'D:\\NEW');
    assert.deepEqual(read(target), after);
    console.log('PASS LNK independent fields, Unicode case, prefix boundary, target structure and no-op identity');
}
