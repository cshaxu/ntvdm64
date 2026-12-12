import assert from 'node:assert/strict';
import { temporaryCvid } from './cvid-render.mjs';
import { createHash } from 'node:crypto';
import fs from 'node:fs';
import path from 'node:path';
import test from 'node:test';
import { fileURLToPath } from 'node:url';

const root = fileURLToPath(new URL('../../', import.meta.url));
const records = JSON.parse(fs.readFileSync(path.join(root,
    'docs/etc/evidence/t495-s14-p5-result.json'), 'utf8')).files;

const adapted = {
    "sevid000.c": "ae591dac7892c4c548a3ae2b217f969305af4af92fb4cf48c148f67cce945c38",
    "sevid001.c": "ece1b4c5d53374d8df0f5e7150afa396e2e7bffa3e69cb6445f72ecc651f746a",
    "sevid016.c": "b85fbbc40981a6f5391faeb008ab07a1d27d399f65bb28c6c9e96c942ae09eab",
    "sevid017.c": "3a074c8d186dcc0d4feae9d04a8345e17b3b7e8ec0bb5b32ec2dbae7213e7655",
    "sevid018.c": "58ba806190a3fa26d11c5de8125a5c91cc0421053b7300b0355cb9d7d0fe14cb",
    "sevid019.c": "98e8c13b9889be5014f4a3e5e3d6e32b45758c74609bd9f7d2b01185b0ec9bde",
    "sevid020.c": "7cbf0e5da83d55dd8e01781f36198c74d18e6058bbd1d472b529c30ed9ac677a"
};

for (const variant of ['original', 'new']) {
    test('C-VID template round trip: ' + variant, t => {
        const out = temporaryCvid(variant, fn => t.after(fn));
        assert.equal(records.length, 34);
        assert.deepEqual(fs.readdirSync(out).sort(), records.map(r => r.file).sort());
        for (const { file, xp_blob, post } of records) {
            const bytes = fs.readFileSync(path.join(out, file));
            assert(!bytes.includes(13), file);
            if (variant === 'original') {
                const blob = createHash('sha1').update('blob ' + bytes.length + '\0').update(bytes);
                assert.equal(blob.digest('hex'), xp_blob, file);
            } else {
                assert.equal(createHash('sha256').update(bytes).digest('hex'), adapted[file] ?? post, file);
            }
        }
    });
}
