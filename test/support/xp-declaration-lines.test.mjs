import assert from 'node:assert/strict';
import { createHash } from 'node:crypto';
import fs from 'node:fs';
import test from 'node:test';

// XP SP1 a2f6d7c93. Check logical source coordinates independent of physical
// placement, so restoring more code above a declaration is allowed.
const samples = [
    ['src/non-mvdm/com/ole32/olethunk/olethk32/thoputil.cxx',
        167, 167, 'c0e45b12b8b59d68ed80bbc2a38c96cf22d9a9c04351e24326fd3a6c3c7fb2e7', 'struct SHrMapping'],
    ['src/non-mvdm/windows/core/ntuser/client/clmsg.c',
        240, 251, '922f64314d2b8343e76a086b760836565898b122b0ec51e44c461b8f38d0fc9b', 'WORD'],
    ['src/non-mvdm/windows/core/ntuser/client/clmsg.c',
        1262, 1270, '65f1f28acd6bc030cdae70fed13ccb75e42d235675c8ad71f49d033c75d6bf3c', 'LRESULT DefWindowProcWorker('],
    ['src/non-mvdm/windows/core/ntuser/client/winmgrc.c',
        1796, 1802, 'afa13bbcfd63b3e4d09dfaf7e22b385d9ae921a2861dacf00723538aa9ef2a6d', '#define MINSCROLL 10'],
    ['src/non-mvdm/windows/core/ntuser/kernel/queue.c',
        1047, 1056, '8cf5f18720e453a7ddb66a966aef89d73908daddd19121c3927e06f3a61aa2d1', 'VOID SetAppStarting('],
    ['src/non-mvdm/windows/core/ntuser/kernel/queue.c',
        1441, 1452, 'fdcbc0ee2defb74b4bf639d273f103577ea00c46fd71fb304f89d9b65b613665', 'VOID ClearQueueServerEvent('],
    ['src/non-mvdm/windows/core/ntuser/kernel/server.c',
        2305, 2311, '3d25696851116eca4ed1492ed441daeff1b0c975ef787a410cb6e6bea46c5f32', 'BOOL IsDBCSEnabledSystem()'],
    ['src/non-mvdm/windows/core/ntuser/kernel/server.c',
        2922, 2929, '98dcde35ae9bd93b0623d28f2c5975bebc0fecfc50a8550456da72aefd83a1c6', 'BOOL TellGdiToGetReady();'],
];

test('XP declaration comments retain original bytes and diagnostic lines', () => {
    for (const [file, start, last, digest, declaration] of samples) {
        const source = fs.readFileSync(new URL('../../' + file, import.meta.url), 'latin1');
        let logical = 1;
        let block = '';
        let found = false;
        for (const line of source.match(/[^\n]*\n|[^\n]+$/g)) {
            const marker = /^\s*#\s*line\s+(\d+)/.exec(line);
            if (marker) {
                logical = Number(marker[1]);
                continue;
            }
            if (logical >= start && logical <= last) block += line;
            if (logical === last + 1 && line.trim() === declaration) found = true;
            ++logical;
        }
        assert.ok(found, file + ' missing declaration at ' + (last + 1));
        assert.equal(createHash('sha256').update(block, 'latin1').digest('hex'), digest, file);
    }
});

test('XP whitespace around the memory header and USER queue boundaries', () => {
    const source = file => fs.readFileSync(new URL('../../src/' + file, import.meta.url), 'latin1');
    assert.match(source('mvdm-host/softpc.new/host/src/nt_mem.c'),
        /    }\n\n(?:#line 252\n)?    \/\*\n     \* Initialise linked list with pointers/);
    const queue = source('non-mvdm/windows/core/ntuser/kernel/userk.h');
    assert.match(queue, / \* QUEUE\.C\n \*\/\n(?:#line 6309\n\n__inline DWORD GetAppCompatFlags2ForPti\(|__inline BOOL IsShellProcess\()/);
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
