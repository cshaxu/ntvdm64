import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions } from '../../support/fixture-process.mjs';

const { RepositoryRoot } = fixtureOptions(['RepositoryRoot']);
const root = path.resolve(RepositoryRoot);
const domainFile = 'src/compat/mvdm_softpc_wow_page_domain.c';
const read = file => fs.readFileSync(path.join(root, file), 'utf8');
const domain = read(domainFile);
const requirements = {
    [domainFile]: [
        '#define MVDM_SOFTPC_HANDLE_ENTRY_BYTES 16u', '#define MVDM_SOFTPC_HANDLE_ENTRY_COUNT 0x10000u',
        'MVDM_SOFTPC_TEB_DESKTOP_INFO 0x5cu', 'MVDM_SOFTPC_TEB_CLIENT_DELTA 0x60u',
        'MVDM_SOFTPC_SERVERINFO_METRICS 0x170u', 'MVDM_SOFTPC_SERVERINFO_COLORS 0x2a0u',
        'MVDM_SOFTPC_SERVERINFO_CURSOR_X 0x304u', 'MVDM_SOFTPC_SERVERINFO_CURSOR_Y 0x308u',
        'static int page_domain_create_desktop_root(void)',
        'int mvdm_softpc_wow_page_domain_client_desktop_ready(void)',
        'int mvdm_softpc_wow_page_domain_set_client_desktop',
        'int mvdm_softpc_wow_page_domain_clear_client_desktop',
        'int mvdm_softpc_wow_page_domain_set_expected_windows_version',
        'int mvdm_softpc_wow_page_domain_publish_cursor',
        'ULONG guest_windows[MVDM_SOFTPC_HANDLE_ENTRY_COUNT];',
        'mvdm_softpc_wow_page_domain_publish_system_color'
    ],
    'src/mvdm-host/wow32/wuman.c': ['*lpT = (BYTE *)gpsi;', 'mvdm_softpc_wow_page_domain_guest_csr_flag()'],
    'src/mvdm-host/wow32/wow32.c': ['gpsi = UserRegisterWowHandlers(&pfnIn, &pfnOut);'],
    'src/compat/wow_user_registration_bridge.c': ['shared = (DWORD)mvdm_softpc_wow_page_domain_guest_shared_info();',
        'mvdm_softpc_wow_page_domain_client_desktop_ready()', 'return shared;'],
    'src/non-mvdm/windows/core/ntuser/client/clglobal.c': ['output->pfnGetFullUserHandle = registered_full_handle;'],
    'src/compat/wow_user_object_bindings.c': ['wow_user_window_full_handle']
};
for (const [file, markers] of Object.entries(requirements)) {
    const source = file === domainFile ? domain : read(file);
    for (const marker of markers) assert(source.includes(marker), file + ' missing ' + marker);
}
const mouse = read('src/mvdm-host/softpc.new/host/src/nt_mouse.c');
const scale = mouse.indexOf('ScaleToWindowedVirtualCoordinates(&mcs->position.x,');
const cursor = mouse.indexOf('mvdm_softpc_wow_page_domain_publish_cursor', scale + 1);
assert(scale >= 0 && cursor > scale && mouse.indexOf('AssembleCallMask', cursor + 1) > cursor,
    'Shared cursor must publish after scaling and before dispatch');
const user = read('src/mvdm-host/wow32/wuser.c');
const setColors = user.indexOf('SetSysColors(');
assert(setColors >= 0 && user.indexOf('mvdm_softpc_wow_page_domain_publish_system_color', setColors + 1) > setColors,
    'SetSysColors must publish shared color data');

const sources = fs.readdirSync(path.join(root, 'src'), { recursive: true, withFileTypes: true })
    .filter(entry => entry.isFile() && entry.name.toLowerCase().endsWith('.c'))
    .map(entry => path.relative(root, path.join(entry.parentPath, entry.name)).split(path.sep).join('/'));
const external = sources.filter(file => file !== domainFile &&
    /mvdm_softpc_wow_page_domain_set_client_desktop\s*\(/i.test(read(file)));
assert.deepEqual(external, [], 'Unexpected desktop producers');
console.log('WOW32_CLIENT_VIEW_B1_OK');
