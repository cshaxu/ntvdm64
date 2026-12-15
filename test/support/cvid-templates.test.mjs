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
    "sevid000.c": "0b275d744d87b084be61a85f1d700b4e77654f38eece977717e749fad2678d1f",
    "sevid001.c": "a88bb3b0cf3b8f7df763d4fc4f8e7137b8c98d2b0708a648dc98db79f8593043",
    "sevid016.c": "e19ff4b883a3e51104f9b60f35dece475ddb35d2fb153a32a82c5643009c118d",
    "sevid017.c": "bea00a9765c2f4a807bab84feb4ccaa40ed67d4ce7961bc13adcc2af87e87db5",
    "sevid018.c": "ed99c63da0edc23ba8e62b8b923c0b855f779ef53bc14833c81fe104659c3ede",
    "sevid019.c": "7b3c957f112a8bf7629a6a2d1582e27a9e450a1daec053b80f561a795b91c546",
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
