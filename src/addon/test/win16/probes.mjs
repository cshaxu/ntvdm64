// Maintenance-only NASM inputs. Product tests read the checked-in images.
const inputs = {
    'TABTEST.EXE': ['win16/tabstop-guest-snapshot.asm'],
    'TIME95.EXE': ['win16/win95_filetime_probe.asm'],
    'WTIME.EXE': ['win16/early-timing.asm'],
    'LFNTEST.EXE': ['dos/observation/guest_lfn_probe.asm', '-DWOW'],
    'EMBTEST.EXE': ['win16/wow_embedding_guest.asm'],
    'KERNTEST.EXE': ['win16/wow_kerning_guest.asm'],
    'PALTEST.EXE': ['win16/wow_palette_guest.asm'],
    'MMTPROBE.DLL': ['win16/win16_multimedia_timer_library.asm'],
    'GDIPROBE.EXE': ['win16/win16_gdi_output.asm'],
    'RMMCHECK.EXE': ['win16/ntvdm64-386/win31_startup_contract.asm',
        '-Isrc/addon/test/win16/ntvdm64-386/', '-DW31_EDITOR_ACTIONS="src/addon/test/win16/rmmcompat-witness.inc"']
};
function probe(file, stem, ...flags) {
    inputs[file + '.EXE'] = ['win16/win16_' + stem + '_probe.asm', ...flags.map(flag => '-D' + flag)];
}
for (const [file, stem] of Object.entries({
    CTLPROBE: 'controls', WOACALL: 'native_launch', THPROBE: 'toolhelp',
    PDCANCEL: 'printdlg_cancel', PDGPROBE: 'printdlg_default', DCPROBE: 'dc',
    DIRP: 'directory', WSKPROBE: 'winsock', DDINIT: 'ddeml_init', DDWORD: 'ddeml_window_word',
    TMRPROBE: 'timer', MMTPROB: 'multimedia_timer', SHLPROBE: 'shell', CBTPROB: 'hook',
    WORDPROB: 'window_word', CARETPRB: 'caret', KEYPROBE: 'keyboard', MEDPROBE: 'media'
})) probe(file, stem);
probe('DUAL', 'generic', 'FORCEDOS_STUB');
probe('DIALOG-1', 'common_dialog', 'COMMON_DIALOG_ROUNDS=1');
probe('DLGPROBE', 'dialog', 'COMMON_DIALOG_ROUNDS=2');
probe('DDWORD-SELF', 'ddeml_window_word', 'SELF_CALLBACK_CONTROL');
probe('MMTPROB-MCIOLE', 'multimedia_timer', 'LOAD_ONLY', 'MCIOLE');
probe('MMTPROB-OLESVR', 'multimedia_timer', 'LOAD_ONLY', 'OLESERVER');
probe('MMTPROB-NO-TIMER', 'multimedia_timer', 'NO_TIMER');
probe('COMPLETION', 'winsock_async');
probe('CANCEL', 'winsock_async', 'CANCEL_REQUEST=1');
probe('TASKLOSS', 'winsock_async', 'TASK_LOSS=1');
probe('ASYNCSELECT', 'winsock_async', 'ASYNC_SELECT=1');
probe('ASYNCSELECTTASKLOSS', 'winsock_async', 'ASYNC_SELECT=1', 'ASYNC_SELECT_TASK_LOSS=1');
probe('SHLCHILD', 'shell', 'CHILD');
probe('CBTPROB-STAY', 'hook', 'HOOK_LEAVE_INSTALLED');
for (const format of [49153, 49154]) {
    probe('CLIPREJ-' + format, 'clipreject', 'FORMAT=' + format);
    probe('CLIPREJ-' + format + '-OLE', 'clipreject', 'FORMAT=' + format, 'OLE_ROUNDTRIP');
}
probe('IDLPROBE', 'idle');
probe('IDLPEER', 'idle', 'PEER', 'TICK_LIMIT=12');
probe('IDLPROBE-SHARED', 'idle', 'SHARED_WITNESS', 'TICK_LIMIT=16');
probe('IDLPEER-SHARED', 'idle', 'PEER', 'SHARED_WITNESS', 'NO_REGISTER', 'TICK_LIMIT=4');

const features = ['EXTENSION_WITNESS', 'THREAD_CLIENT_VIEW', 'M4_STRUCTURES', 'M4_REPLY_PAYLOAD',
    'M4_TIMEOUT_PAYLOAD', 'M4_COPYDATA_PROC32', 'CROSS_WORKER', 'PENDING_SEND',
    'CONSTRUCTION', 'CLASSIC_DDE', 'CLASSIC_DDE_TASK_LOSS'];
for (const mask of [6, 70, 134, 31, 294, 518, 1542]) {
    const flags = features.filter((_, bit) => mask & (1 << bit));
    probe('MSGSEND-' + mask, 'message', ...flags);
    probe('MSGRECV-' + mask, 'message', 'RECEIVER', ...flags);
}
probe('DISCOVER', 'discovery');
probe('RAWPROBE', 'raw_spool');
probe('CDLPROBE', 'common_dialog', 'COMMON_DIALOG_ROUNDS=2');
inputs['LFNPATH.EXE'] = ['win16/lfn-path-win16.asm'];
inputs['LFNDEEP.EXE'] = ['win16/lfn-path-win16.asm', '-DLONG_CDS=1'];
for (const [kind, flags] of [['NORMAL', []], ['RETURN', ['CALLBACK_RETURN_ONLY']], ['EXIT', ['OWNER_TASK_EXIT']]]) {
    probe('CLIP-' + kind, 'clipboard', ...flags);
    probe('CLIP-' + kind + '-DIB', 'clipboard', ...flags, 'CLIPBOARD_DIB');
}

const install = "-DW31_INSTALL='" + '@'.repeat(100) + "'";
const win30 = '-DW31_EXPECTED_VERSION=0x0300';
const round = ['-DW31_FULLSCREEN_ROUNDTRIP'];
const schedule = ['-DW31_SCHEDULING_CHECK'];
const trace = [...round, '-DW31_EXIT_RETURN_TRACE'];
const desktop = 'win16/ntvdm64-386/win31_startup_contract.asm';
inputs['BOOT30.EXE'] = [desktop, win30];
for (const [name, flags] of Object.entries({
    ROUND: round, ROUND30: [...round, win30], ROUNDTRACE: trace,
    ROUNDWAIT: [...trace, '-DW31_EXIT_WAIT_TRACE'], PROMPT: [],
    MOUSE: ['-DW31_MOUSE_ONLY'], PAIR: ['-DW31_PROMPT_PAIR'],
    SCHEDULE: schedule, INTERACT: [...schedule, '-DW31_SCHEDULING_INTERACTIVE']
})) inputs[name + '.EXE'] = [desktop, install, '-DW31_PROMPT_CHECK', ...flags];

export default inputs;
