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
    "sevid000.c": "e0786a6e175010ac9eb0a60817e9691cac4a32e762564188588986cec991dbab",
    "sevid001.c": "c99d71b0dda3d72eaf99d6ad40e94b45c69ff5ea683f42bfff6f8c5696cada4b",
    "sevid016.c": "5b1b12d4940d7460f08d7c5002cce4e9153f0e5c582193bdaa28105b8577999c",
    "sevid017.c": "dda97b11b675843a53b52193d485ada043af1f880b68bea89e803590f7133997",
    "sevid018.c": "03cfca855139bdb388c9a1f0974aa88040b0ed508c987a287cf8c49dc42e0d02",
    "sevid019.c": "b0d47aa5e76e904bb12753f91ee82f662154bbd0acc694d29c7bd2b18c941d23",
    "sevid020.c": "ad996293242df536c89ac70c047de3cf892aa7dce8c761e5257d57a45ad7afa6"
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
