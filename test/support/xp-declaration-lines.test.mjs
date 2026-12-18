import assert from 'node:assert/strict';
import { createHash } from 'node:crypto';
import fs from 'node:fs';
import test from 'node:test';

// XP SP1 a2f6d7c93. Original line ranges identify the bytes immediately
// preceding each declaration. C1 permits omissions above those ranges.
const samples = [
    ['src/non-mvdm/com/ole32/olethunk/olethk32/thoputil.cxx',
        2588, 2605, 'a456fd0f576964e8193f31e34bb772fe1652ced57227239bb7f149b9db84cc28', 'SCODE ConvertObjDesc1632(THUNKINFO *pti,'],
    ['src/non-mvdm/windows/core/ntuser/client/clmsg.c',
        240, 251, '922f64314d2b8343e76a086b760836565898b122b0ec51e44c461b8f38d0fc9b', 'WORD'],
    ['src/non-mvdm/windows/core/ntuser/client/clmsg.c',
        1262, 1270, '65f1f28acd6bc030cdae70fed13ccb75e42d235675c8ad71f49d033c75d6bf3c', 'LRESULT DefWindowProcWorker('],
    ['src/non-mvdm/windows/core/ntuser/client/winmgrc.c',
        2107, 2115, '374e4cc67de226713183fee1683fc409f4817b9438695159a80391189264a1be', 'FUNCLOG1(LOG_GENERAL, BOOL, DUMMYCALLINGTYPE, IsWindowInDestroy, HWND, hwnd)'],
    ['src/non-mvdm/windows/core/ntuser/kernel/queue.c',
        1047, 1056, '8cf5f18720e453a7ddb66a966aef89d73908daddd19121c3927e06f3a61aa2d1', 'VOID SetAppStarting('],
    ['src/non-mvdm/windows/core/ntuser/kernel/queue.c',
        1105, 1113, '2be670b0254c685fec021cf11372b156ce7498a0727c3fb6823b003efda33017', 'NTSTATUS zzzInitTask('],
    ['src/non-mvdm/windows/core/ntuser/kernel/server.c',
        2305, 2311, '3d25696851116eca4ed1492ed441daeff1b0c975ef787a410cb6e6bea46c5f32', 'BOOL IsDBCSEnabledSystem()'],
    ['src/non-mvdm/windows/core/ntuser/kernel/server.c',
        2922, 2929, '98dcde35ae9bd93b0623d28f2c5975bebc0fecfc50a8550456da72aefd83a1c6', 'BOOL TellGdiToGetReady();'],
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

test('XP whitespace around the memory header and USER queue boundaries', () => {
    const source = file => fs.readFileSync(new URL('../../src/' + file, import.meta.url), 'latin1');
    assert.match(source('mvdm-host/softpc.new/host/src/nt_mem.c'),
        /    }\n\n(?:#line 252\n)?    \/\*\n     \* Initialise linked list with pointers/);
    const queue = source('non-mvdm/windows/core/ntuser/kernel/userk.h');
    assert.match(queue, / \* QUEUE\.C\n \*\/\n(?:\n__inline DWORD GetAppCompatFlags2ForPti\(|__inline BOOL IsShellProcess\()/);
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
