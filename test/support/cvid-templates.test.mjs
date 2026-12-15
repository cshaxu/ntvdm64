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
    "sevid000.c": "82e0d9d4a6c17ced37f45e475e6fc7713fda8ca9bdbf9113ca7811987c234de2",
    "sevid001.c": "831488452c891c72bed94dcb2b466e1650383f66961f90170cc0ff825736c12e",
    "sevid016.c": "365c4a9db7bdd993566a1be2d04501de4dce21cc77136307e184f95fb1dd272f",
    "sevid017.c": "4d7398bfcb8e29531e8a4b90e05aa69c4d0d2a4fcdf2e43f1ab69266a80e81e0",
    "sevid018.c": "629ca02b4f3b9678a8e61cd33137872c99979bf04e132cbe7ead8b4d7c57e151",
    "sevid019.c": "5dd4890490207bbfcfb77644ff846baa2e2eca2410f1e34d09cc472b9a2d4afb",
    "sevid020.c": "0de6c0db3e587239c6ad5781a92e977b987414acf19234bb10745aacd4312e7c"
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
