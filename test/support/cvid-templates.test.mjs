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
    "sevid000.c": "e89f9711931b40ce27109ddf994200fc7afa3faf7144f12faf5528b26ef5a55a",
    "sevid001.c": "c04c195934096cfd152786e31be9f0f2d1fe4d8cb6f2ee9e8b1116fa8c314467",
    "sevid016.c": "4248b926da422a854d776569a747b0fc757432f5ada3671cfdff9ec82b7c56f4",
    "sevid017.c": "d9b290b78dca1c709172b126d1671bb78ba71b00a333b0ea6cf7cbe6e8c8ebf0",
    "sevid018.c": "26fa8e7b39360d54f9f9818a9f3d7626e88c5b8aaa1d49065759c9b7cf3e5b1d",
    "sevid019.c": "66dc3236537c5bafa5558f488ab32626f7905376e5733c2448e7266babab67d4",
    "sevid020.c": "3ad5bc3b72103303c5f4a5f2e1a38e38ee3fe9c5927c9e3d91d52e3172f5e49e"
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

// The XP tables still contain direct bulk entries. CCPU consumes byte/word
// callbacks only. Re-audit the deferred rules before widening that boundary.
test('C-VID: SAS registers bulk callbacks without consuming them', () => {
    const sas = fs.readFileSync(path.join(root, 'src/mvdm-host/softpc.new/base/ccpu386/ccpusas4.c'), 'latin1');
    function check(source) {
        const uses = source.replace(/\/\*[\s\S]*?\*\/|\/\/[^\n]*/g, ' ')
            .replace(/^\s*#define\s+read_[bw]_(?:page|move|fill)_ptrs\b.*$/gm, '')
            .replace(/\b([bw]_(?:fill|move))_ptrs\s*\[\w+\]\s*=\s*[\s\w()*]*handlers\s*->\s*\1\s*\)\s*;/g, '')
            .replace(/\b[bw]_(?:fill|move)_ptrs\s*\[\s*TYPE_RANGE\s*\]/g, '')
            .replace(/\b[bw]_(?:fill|move)_ptrs\s*\[[^\]\n]+\]\s*=(?!=)/g, '');
        assert.ok(!/\b(?:read_[bw]_page|(?:read_)?[bw]_(?:move|fill))_ptrs\b/.test(uses));
        assert.ok(!/(?:\.|->)\s*(?:d_(?:read|write)|str_(?:(?:fwd|bwd)_)?read|[bwd]_(?:(?:(?:fwd|bwd)_)?move|fill))\b/.test(uses));
        assert.ok(!/\b(?:(?:read_str|read_dword|write_dword|move|fill)_\w*ev_glue|getVideomark_string|S_2\d{3}_\w*(?:Dword|String|Move|Fill)\w*)\b/.test(uses));
    }
    check(sas);
    check('read_pointers.w_read(addr); read_b_write_ptrs(i); b_fill_ptrs[i] = fn;');
    for (const use of ['handlers->b_fill(addr)', 'read_b_page_ptrs(i)', 'p = w_fill_ptrs[i]', 'read_pointers.str_read',
        'c_ev_read_ptr.d_read', 'p->d_write', 'move_byte_fwd_ev_glue', 'S_2089_RdMode0Chain2DwordRead'])
        assert.throws(() => check(use), assert.AssertionError);
});
