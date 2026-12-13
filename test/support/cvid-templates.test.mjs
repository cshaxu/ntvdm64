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
    "sevid000.c": "55058b8bc22e8d5a45d5737ee9a29e8df5410935ea72b89412714277c0c06b3c",
    "sevid001.c": "831488452c891c72bed94dcb2b466e1650383f66961f90170cc0ff825736c12e",
    "sevid016.c": "43db910f1deb5b4de8448806cc40342496da98f80243a7f21b7530776dc62151",
    "sevid017.c": "ab35ed1d02fa1646767f48ff862de07746b8e90ec05d3fb0c2c0f9ab893ba11e",
    "sevid018.c": "a4832463a91a4d2a0d61cd56c5c236e511462368cbaedf9e0f14b077f896047c",
    "sevid019.c": "2074690cba11f3444430f615b1c1490ac2fcbc4324189036af1c245a99ace9c1",
    "sevid020.c": "688795dc9539cbb2abf42ae5ed58d901287481bd26da2b358792d27cd481f11b"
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
