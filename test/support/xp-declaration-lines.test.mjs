import assert from 'node:assert/strict';
import { createHash } from 'node:crypto';
import fs from 'node:fs';
import test from 'node:test';

// XP SP1 a2f6d7c93. Original line ranges identify the bytes immediately
// preceding each declaration. C1 permits omissions above those ranges.
const samples = [
    ['src/non-mvdm/public/sdk/inc/ntverp.h',
        11, 26, 'f1b169f07944c57019a95ef50dfb7c7b6106df821887efdf44035189478bdb6e', '#define VER_PRODUCTBUILD_QFE        1106'],
    ['src/non-mvdm/public/internal/shell/inc/pif.h',
        513, 516, '2c240a2b221f6205626980aac575d651ee989ceb881064c7a75a09a014147d61', '#define PIFEXTSIGSIZE   16                  // Length of extension signatures'],
    ['src/non-mvdm/public/internal/shell/inc/pif.h',
        592, 594, 'a07b689365f33e81b45244725101685c9225bc4353ad7664537c8a046c696866', 'typedef struct STDPIF {                     /* std */ //Examples'],
];

test('XP declaration comments retain original bytes next to each declaration', () => {
    for (const [file, start, last, digest, declaration] of samples) {
        const source = fs.readFileSync(new URL('../../' + file, import.meta.url), 'latin1');
        const lines = source.match(/[^\n]*\n|[^\n]+$/g);
        const count = last - start + 1;
        const found = lines.some((line, i) => {
            if (i < count || line.trim() !== declaration) return false;
            const block = lines.slice(i - count, i).join('');
            return createHash('sha256').update(block, 'latin1').digest('hex') === digest;
        });
        assert.ok(found, `${file} missing XP lines ${start}–${last} before ${declaration}`);
    }
});

test('XP whitespace around the memory header and PIF structure boundaries', () => {
    const source = file => fs.readFileSync(new URL('../../src/' + file, import.meta.url), 'latin1');
    assert.match(source('mvdm-host/softpc.new/host/src/nt_mem.c'),
        /    }\n\n(?:#line 252\n)?    \/\*\n     \* Initialise linked list with pointers/);
    const pif = source('non-mvdm/public/internal/shell/inc/pif.h');
    assert.match(pif, /#ifndef RC_INVOKED\n#pragma pack\(1\) +\/\* Assume byte packing throughout \*\/\n#endif  \/\* RC_INVOKED \*\//);
});

test('XP CCPU 32-bit setters keep native defaults separately from debugger imports', () => {
    const source = fs.readFileSync(new URL('../../src/mvdm-host/inc/softpc.h', import.meta.url), 'latin1');
    for (const reg of ['EAX', 'ECX', 'EDX', 'EBX', 'ESP', 'EBP', 'ESI', 'EDI', 'EIP', 'EFLAGS']) {
        assert.ok(source.includes(`extern VOID set${reg}(ULONG val);`), reg);
        assert.ok(source.includes(`extern VOID WINAPI set${reg}(ULONG);`), reg);
    }
    for (const reg of ['AX', 'ES'])
        assert.ok(source.includes(`extern VOID NTVDM_EXPORTED_SETTER set${reg}(USHORT val);`), reg);
});
