import assert from 'node:assert/strict';
import test from 'node:test';
import { fileURLToPath } from 'node:url';
import { verifyBoundary } from '../../../tools/audit/verify-library-build-boundary.mjs';

const repo = fileURLToPath(new URL('../../../', import.meta.url)).replaceAll('\\', '/');
const object = 'obj/compat/probe.obj';

function check(source, header, { include, prerequisite } = {}) {
    const output = {
        commands: 'cl /I"' + repo + 'src" ' + (include ? '/I"' + repo + include + '" ' : '') +
            '/Fo' + object + ' "' + repo + 'src/compat/' + source + '"',
        deps: object + ': #deps 1, deps mtime 1 (VALID)\n    ../../../../' + header + '\n',
        inputs: '../../../../src/compat/' + source + '\n' + (prerequisite ? '../../../../' + prerequisite + '\n' : '')
    };
    return verifyBoundary('x86/worker', ['ntvdm.exe'], (_, tool) => output[tool]);
}

test('library build boundary accepts platform inputs and rejects forbidden dependencies', () => {
    let controls = 0;
    function accept(source, header, extras) {
        assert.equal(check(source, header, extras), 1);
        ++controls;
    }
    function reject(source, header, extras, reason = /: reads /) {
        assert.throws(() => check(source, header, extras), reason);
        ++controls;
    }

    const layout = 'src/compat/include/';
    const cpu = 'src/mvdm-host/softpc.new/base/ccpu386/';
    const sdk = 'src/non-mvdm/public/sdk/inc/';
    const page = 'mvdm_softpc_wow_page_domain.c';
    const video = 'mvdm_softpc_text_video.c';
    accept(page, layout + 'mvdm_cpu_access.h');
    reject(page, sdk + 'nt.h');
    reject(page, cpu + 'c_addr.h');
    accept(video, layout + 'mvdm_softpc_text_video.h');
    reject(video, 'src/mvdm-host/softpc.new/host/inc/nt_graph.h');
    reject(video, 'build/.ninja/msvc-x86-release/worker/generated/text_video_gfx.h');

    for (const [source, header, privateHeader] of [
        ['base_dispatch.c', 'base_transport.h', 'src/non-mvdm/base/win32/inc/basemsg.h'],
        ['base_process.c', 'base_process.h', 'src/non-mvdm/public/internal/base/inc/ntcsrsrv.h']
    ]) {
        accept(source, layout + header, { include: 'src/compat/include' });
        reject(source, privateHeader);
        reject(source, layout + header, { include: sdk }, /include root/);
    }
    reject('host_context.c', 'src/mvdm-host/softpc.new/base/inc/xt.h');

    for (const source of ['wow_edit_state_bindings.c', 'wow_window_client_state_bindings.c',
        'wow_window_creation_binding.c', 'wow_window_words_binding.c']) {
        const header = layout + 'wow_window_access_provider.h';
        accept(source, header);
        reject(source, 'src/non-mvdm/windows/core/ntuser/inc/user.h');
        reject(source, header, { include: sdk }, /include root/);
    }
    for (const source of ['dbg_registers.c', 'mvdm_keyboard_reset.c', 'mvdm_softpc_descriptor_fields.c',
        'mvdm_softpc_effective_address.c', 'mvdm_redirector_async.c', 'mvdm_softpc_mouse_bridge.c',
        'mvdm_vm_binding.c', 'mvdm_vm_bridge.c', 'mvdm_vm_capture.c', 'mvdm_vm_command_entry.c',
        'mvdm_vm_continuation.c', 'mvdm_vm_guest_io.c', 'mvdm_vm_input_bop.c',
        'mvdm_vm_notification.c', 'mvdm_vm_wake.c']) {
        accept(source, layout + 'mvdm_cpu_access.h');
        reject(source, cpu + 'c_main.h');
    }
    accept('mvdm_softpc_termination.c', layout + 'host_context.h');
    reject('mvdm_softpc_termination.c', 'src/mvdm-host/softpc.new/host/inc/host_def.h');

    for (const source of ['mvdm_vdm_tib.c', 'mvdm_monitor_printer.c']) {
        const header = layout + 'monitor_context.h';
        accept(source, header);
        reject(source, 'src/non-mvdm/public/internal/base/inc/vdm.h');
        reject(source, 'src/mvdm-host/inc/doswow.h');
        reject(source, header, { include: 'src/non-mvdm/public/internal/base/inc' }, /include root/);
        reject(source, header, { include: 'src/mvdm-host/inc' }, /include root/);
    }

    const address = 'mvdm_softpc_effective_address.c';
    for (const layer of ['common', 'frontend-base', 'ntvdm-exe']) reject(address, 'src/' + layer + '/private.h');
    reject(address, layout + 'host_context.h', { include: 'src/ntvdm-exe' }, /include root/);
    reject(address, layout + 'host_context.h', { prerequisite: 'src/ntvdm-exe/private.h' }, /build prerequisite/);
    assert(controls > 0);
});
