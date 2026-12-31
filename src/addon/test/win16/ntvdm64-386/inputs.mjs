// Precompiled combinations shared by the fixture selector and the manual refresh.
const install = "-DW31_INSTALL='" + '@'.repeat(100) + "'";
const inputs = {
    'W31CHECK.EXE': ['win16/ntvdm64-386/win31_startup_contract.asm', '-Isrc/addon/test/win16/ntvdm64-386/'],
    'PROFILE.EXE': ['win16/ntvdm64-386/win31_empty_profile_probe.asm', '-Isrc/addon/test/win16/ntvdm64-386/'],
    'DDE.EXE': ['win16/ntvdm64-386/win31_progman_dde_probe.asm', '-Isrc/addon/test/win16/ntvdm64-386/'],
    'PATINV.EXE': ['win16/ntvdm64-386/win31_patinvert_probe.asm', '-Isrc/addon/test/win16/ntvdm64-386/'],
    'GRID31.EXE': ['win16/ntvdm64-386/win31-identity.asm', '-DCHAIN_EDITORS=1'],
    'MIDIOK.EXE': ['win16/ntvdm64-386/win31_startup_contract.asm',
        install, '-DW31_MIDI_WARNING', '-DCHAIN_EDITORS=1', '-Isrc/addon/test/win16/ntvdm64-386/'],
    'PLAY31.EXE': ['win16/ntvdm64-386/win31_startup_contract.asm',
        install, '-DW31_AUDIO=2', '-DW31_AUDIO_TASK', '-DEDITOR_BOOT9X=0', '-Isrc/addon/test/win16/ntvdm64-386/'],
    'AUDIO.MID': ['win16/ntvdm64-386/midi_tones.asm'],
    'JFTMIG.COM': ['dos/lfncmp95/jft-migration.asm'],
    'ONLY.COM': ['dos/multitask/win95-guest-only.asm'],
    'REJECT.COM': ['dos/multitask/win95-guest-only.asm', '-DREJECT_NATIVE=1'],
    'SCHED.COM': ['dos/multitask/win31-scheduling-child.asm', install],
    'VMDCALL.COM': ['dos/ntvdm64-386/mouse-vmd-callout.asm'],
    'SCANLINE.COM': ['dos/ntvdm64-386/scanline-control.asm'],
    'LOGOTEST.COM': ['dos/private-drives/bootlogo.asm'],
    'DOSVER.COM': ['dos/private-drives/dos-version.asm'],
    'DOSEXEC.COM': ['dos/private-drives/dos-version-exec.asm'],
    'XMS.COM': ['dos/private-drives/xms.asm'],
    'NESTCHK.COM': ['dos/private-drives/nested-map.asm'],
    'MULTIDOS.COM': ['dos/private-drives/multivol-dos.asm'],
    'MULTIWIN.COM': ['dos/private-drives/multivol-dos.asm', '-DLAUNCH_WINDOWS'],
    'MULTINOD.COM': ['dos/private-drives/multivol-dos.asm', '-DEXPECT_NO_DRIVER'],
    'BOOT95.COM': ['dos/private-drives/setup-boot.asm'],
    'AGAIN95.COM': ['dos/private-drives/setup-boot.asm', '-DNO_INIT'],
    'SETTEST.COM': ['dos/private-drives/setup-boot.asm', '-DSETVER_ONLY'],
    'DIRECT.COM': ['dos/private-drives/setup-boot.asm', '-DDIRECT_INIT'],
    'OBS95.COM': ['dos/private-drives/setup-observer.asm'],
    'INIT95.COM': ['dos/private-drives/version-wrapper-control.asm'],
};

for (const version of ['30', '31', '32', '95', '98', 'ME'])
    inputs['VM' + version + '.EXE'] = ['win16/ntvdm64-386/editor.asm', install, '-DEDITOR_VERSION=' + (version === 'ME' ? "'ME'" : version),
        '-Isrc/addon/test/win16/ntvdm64-386/'];

for (const role of ['A', 'B']) {
    const args = [install, "-DROLE='" + role + "'"];
    for (const prefix of ['VM', 'VMN', 'VMH', 'VMNH']) {
        const flags = [];
        if (prefix.includes('N')) flags.push('-DPAIR_NATIVE');
        if (prefix.includes('H')) flags.push('-DPAIR_HOST');
        inputs[prefix + role + '.COM'] = ['dos/private-drives/vm_pair.asm', ...args, ...flags];
    }
    inputs['VMP' + role + '.COM'] = ['dos/private-drives/vm_parent.asm', ...args];
}

const real = 'CONTINUATION REAL_COMMAND';
const native = real + ' PRODUCTION_NATIVE_ONLY';
const order = native + ' ORDERED_COMMAND';
const grid = order + ' GUEST_GRID_CONTROL';
const video = 'CONTINUATION VIDEO_APPLICATION';

function variants(source, rows) {
    for (const [name, flags] of Object.entries(rows)) {
        const args = flags ? flags.split(' ').map(key => '-D' + key + (key.includes('=') ? '' : '=1')) : [];
        inputs[name + '.COM'] = ['dos/ntvdm64-386/dos-' + source + '.asm', ...args];
    }
}

variants('identity', {
    IDBASE: '',
    IDEXEC: real,
    IDNEST: real + ' NESTED_COMMAND',
    IDCUSTOM: real + ' CUSTOM_COMMAND',
    ID95: 'WIN95_ORDERED_PROOF',
    ID95EXEC: 'WIN95_ORDERED_PROOF CONTINUATION REAL_COMMAND PRODUCTION_NATIVE_ONLY',
    ID95LFN: 'WIN95_ORDERED_PROOF WIN95_LFN_PAIR',
    ID95CMD: 'WIN95_ORDERED_PROOF CONTINUATION REAL_COMMAND PRODUCTION_NATIVE_ONLY PRODUCTION_COMSPEC_ONLY',
    IDGRID: real + ' ORDERED_COMMAND RESIZED_COMMAND VISIBLE_RESIZED_COMMAND VISIBLE_RESIZE_ROUNDTRIP PRODUCTION_NATIVE_ONLY',
    IDEDIT: real + ' ORDERED_COMMAND RESIZED_COMMAND VISIBLE_RESIZED_COMMAND VISIBLE_RESIZE_ROUNDTRIP CHAIN_EDITORS PRODUCTION_NATIVE_ONLY',
    IDPAIR: 'DIRECTORY_PAIR',
    IDORD: real + ' ORDERED_COMMAND PRODUCTION_NATIVE_ONLY',
    IDPROD: native,
    IDCOM: native + ' PRODUCTION_COMSPEC_ONLY',
    IDCONT: 'CONTINUATION',
    IDKEY: 'KEYBOARD',
    IDBLOCK: 'CONTINUATION KEYBOARD BLOCKED_KEYBOARD',
    IDVIDEO: video,
    IDCONKEY: 'CONTINUATION KEYBOARD',
    IDCNSUME: 'CONTINUATION KEYBOARD BLOCKED_KEYBOARD CONSUME_KEYBOARD',
    IDYIELD: 'CONTINUATION DIRECTORY_YIELD',
    IDCDS: 'CONTINUATION DIRECTORY_YIELD DIRECTORY_NETCDS',
    IDCDONLY: 'CONTINUATION DIRECTORY_NETCDS',
    IDNATCMD: native + ' PRODUCTION_COMSPEC_ONLY ORDERED_COMMAND',
    IDNORDER: order + ' DIRECT_IMAGE_ONLY',
    IDRESUME: order + ' DIRECT_IMAGE_ONLY GUEST_RESUME_ORDER',
    IDRESIZE: order + ' RESIZED_COMMAND',
    IDSHOW: order + ' RESIZED_COMMAND VISIBLE_RESIZED_COMMAND',
    IDGCTL: grid,
    IDGFONT: grid + ' GUEST_CUSTOM_FONT',
    IDGSW: grid + ' GUEST_GRID_SWITCH',
    IDGSCAN: grid + ' GUEST_GRID_SWITCH GUEST_SCANLINE_CONTROL',
    IDGFSW: grid + ' GUEST_GRID_SWITCH GUEST_CUSTOM_FONT',
    IDGFSCA: grid + ' GUEST_GRID_SWITCH GUEST_CUSTOM_FONT GUEST_SCANLINE_CONTROL',
    IDMAP: real + ' NESTED_COMMAND NESTED_MAP_DIRECT',
    IDMISS: real + ' NESTED_COMMAND NESTED_MAP_DIRECT NESTED_MAP_MISSING',
    IDNESTP: native + ' NESTED_COMMAND',
    IDVFONTS: video + ' VIDEO_DISTINCT_FONTS',
    IDVSHORT: video + ' VIDEO_SHORT_FONT',
    IDVBOTH: video + ' VIDEO_SHORT_FONT VIDEO_DISTINCT_FONTS',
    IDVBIOS: video + ' VIDEO_FONT_CONTROL',
    IDVEARLY: video + ' VIDEO_FONT_CONTROL VIDEO_FONT_EARLY_CONTROL',
    IDVDIR: video + ' VIDEO_FONT_DIRECT_CONTROL',
    IDVDIRE: video + ' VIDEO_FONT_DIRECT_CONTROL VIDEO_FONT_EARLY_CONTROL',
    IDVLIN: video + ' VIDEO_FONT_DIRECT_CONTROL VIDEO_FONT_LINEAR_CONTROL',
    IDVLINE: video + ' VIDEO_FONT_DIRECT_CONTROL VIDEO_FONT_LINEAR_CONTROL VIDEO_FONT_EARLY_CONTROL',
    IDCP437: order + ' GUEST_CODEPAGE=437',
    IDCP850: order + ' GUEST_CODEPAGE=850',
    IDREADS: native + ' UNREAD_INPUT UNREAD_MODE=sequence',
    IDREADR: native + ' UNREAD_INPUT UNREAD_MODE=repeat',
    IDREADF: native + ' UNREAD_INPUT UNREAD_MODE=function',
    IDREADE: native + ' UNREAD_INPUT UNREAD_MODE=extended',
    IDREADO: native + ' UNREAD_INPUT UNREAD_MODE=oem',
});

variants('retirement', {
    IDRET: '',
    IDRETCMD: 'RETIRE_COMMAND',
});

variants('reuse', {
    IDREUSE: '',
    IDRMAP: 'REUSE_MAP_CHECK',
    IDRCMD: 'RETIRE_COMMAND',
    IDRMPCMD: 'REUSE_MAP_CHECK RETIRE_COMMAND',
});

export default inputs;
