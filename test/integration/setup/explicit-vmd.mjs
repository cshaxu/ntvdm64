import { checkedPath } from '../../support/output-path.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';

// Win31 treats both mouse and device as enhanced-mode device sources.
const [source, output] = process.argv.slice(2);
let enhanced = false, sections = 0;
const result = fs.readFileSync(source, 'latin1').replace(/^([^\r\n]*)(\r\n|\n|\r|$)/gm, (line, body, eol) => {
    const header = /^\s*\[([^\]]+)\]/.exec(body);
    if (header) {
        enhanced = header[1].trim().toLowerCase() === '386enh';
        if (enhanced) {
            ++sections;
            return body + (eol || '\r\n') + 'device=*vmd' + eol;
        }
    }
    return enhanced && /^\s*(mouse|device)\s*=\s*\*vmd\s*(;.*)?$/i.test(body) ? '' : line;
});
assert.equal(sections, 1, 'Expected one Win31 [386Enh] section');
fs.writeFileSync(checkedPath(output), result, { encoding: 'latin1', flag: 'wx' });
