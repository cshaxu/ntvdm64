import assert from 'node:assert/strict';

export const wowMessageSources = [
    'src/mvdm-host/inc/wow.h', 'src/non-mvdm/public/internal/windows/inc/wowuserp.h',
    'src/compat/include/wow_window_dispatch_bindings.h',
    ...['wow_message_lifetime.h', 'wow_message_progress.h', 'wow_control_message_abi.h']
        .map(name => 'src/compat/include/' + name),
    ...['wmdisp32.c', 'wmdisp32.h', 'wmsg16.c', 'wmsgcb.c', 'wparam.c', 'walias.h', 'wudlg.c', 'walloc16.c',
        'wcntl32.c', 'wcommdlg.c', 'wowhooks.c'].map(name => 'src/mvdm-host/wow32/' + name)
];

export function assertWowMessageWitness(output, transaction) {
    assert.match(output, /COMBO_DIR modes=4 errors=0 exact_functions=2 guest_proof=0/);
    assert.match(output, /MESSAGE_CONSTRUCTION failures=0 scenarios=\d+ abi=72 scratch_offset=56 scratch_slots=4 parm=16/);
    if (!transaction) return;
    assert.match(output, /DIALOG_CREATION cases=18 errors=0/);
    assert.match(output, /NOTIFY_STACK normal=1 abort=1 copydata=1 errors=0/);

    assert.match(output, /TRANSACTION_GROUP errors=0 heap_families=19 nested=1 global_locks=1 stack=1 cbt=1 guest_proof=0/);
    assert.equal([...output.matchAll(/^HOOK_COMPLETION family=([01]) mode=([0-3]) trapped=([01]) restored=([01])\r?$/gm)].length,
        8, 'Missing journal/mouse completion paths');
    assert.match(output, /COMMON_DIALOG modes=7 errors=0 guest_proof=0/);
    assert.match(output, /DIALOG_GROUP errors=0 original_control=0 guest_proof=0/);
    assert.equal([...output.matchAll(/^DIALOG_ENTRY original=0 mode=/gm)].length, 5, 'Missing dialog entry cases');
    assert.equal([...output.matchAll(/^ISDIALOG_ENTRY original=0 mode=/gm)].length, 3, 'Missing IsDialogMessage entry cases');
    const families = [...output.matchAll(/^TRANSACTION_FAMILY index=(\d+) message=([0-9A-F]+) modes=5 errors=0 copy_fault=([01])\r?$/gm)];
    assert.equal(families.length, 19, 'Each delegated heap family must complete its five cases');
    for (const [index, [, family, , copyFault]] of families.entries()) {
        assert.equal(Number(family), index, 'Family ordering missing');
        if (![4, 11, 14, 16].includes(index)) assert.equal(copyFault, '1', 'Missing actual constructor-copy fault');
    }
}
