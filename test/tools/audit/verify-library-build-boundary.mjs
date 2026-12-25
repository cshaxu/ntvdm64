import assert from 'node:assert/strict';
import fs from 'node:fs';
import test from 'node:test';
import { fileURLToPath } from 'node:url';
import { verifyBoundary, verifyFrontendProviders } from '../../../tools/audit/verify-library-build-boundary.mjs';

const repo = fileURLToPath(new URL('../../../', import.meta.url)).replaceAll('\\', '/');
const object = 'obj/compat/probe.obj';

test('an unused archive or a symbol from the wrong owner cannot witness NTCON linkage', () => {
    const map = ' kvm_window_create 0000000140009000 f   kvm-window:window.c.obj\n' +
        ' kvm_base_hotkey_matcher_submit 0000000140010230 f   kvm-base:hotkey.c.obj\n';
    verifyFrontendProviders(map);
    assert.throws(() => verifyFrontendProviders(map.split('\n')[0]), /kvm-base/);
    assert.throws(() => verifyFrontendProviders(map.replace('kvm-window:', 'frontend-window:')), /kvm-window/);
});

function check(source, header, { include, prerequisite, owner = 'compat' } = {}) {
    const unit = 'src/' + owner + '/' + source;
    assert(fs.existsSync(repo + unit), 'Missing source fixture: ' + unit);
    const output = {
        commands: 'cl /I"' + repo + 'src" ' + (include ? '/I"' + repo + include + '" ' : '') +
            '/Fo' + object + ' "' + repo + unit + '"',
        deps: object + ': #deps 1, deps mtime 1 (VALID)\n    ../../../../' + header + '\n',
        inputs: '../../../../' + unit + '\n' + (prerequisite ? '../../../../' + prerequisite + '\n' : '')
    };
    return verifyBoundary('x86/worker', ['ntvdm.exe'], (_, tool) => output[tool]);
}

test('library build boundary accepts platform inputs and rejects forbidden dependencies', () => {
    let controls = 0;
    function accept(source, header, extras) {
        assert(fs.existsSync(repo + header), 'Missing header fixture: ' + header);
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
    const page = 'private/wow_page.c';
    const video = 'private/vga_text.c';
    accept(page, layout + 'mvdm_cpu_access.h');
    reject(page, sdk + 'ntverp.h');
    reject(page, cpu + 'c_addr.h');
    accept(video, layout + 'mvdm_softpc_text_video.h');
    reject(video, 'src/mvdm-host/softpc.new/host/inc/nt_graph.h');
    reject(video, 'build/.ninja/msvc-x86-release/worker/generated/text_video_gfx.h');

    for (const source of ['private/launch_dispatch.c', 'private/launch_worker.c']) {
        accept(source, layout + 'base_transport.h', { include: 'src/compat/include' });
        accept(source, 'src/compat/private/basemsg.h', { include: 'src/compat/private' });
        reject(source, 'src/non-mvdm/base/win32/inc/basemsg.h');
        reject(source, layout + 'base_transport.h', { include: sdk }, /include root/);
    }
    reject('private/host_context.c', 'src/mvdm-host/softpc.new/base/inc/xt.h');
    for (const source of ['private/wow32/entries.c', 'private/wow32/dispatch.c',
        'private/wow32/wow_window.c', 'wow32/handlers.c']) {
        const header = 'src/compat/private/wow32/wow_task_entry.h';
        accept(source, header, { include: 'src/compat/private/wow32' });
        reject(source, 'src/mvdm-host/wow32/precomp.h');
        reject(source, header, { include: sdk }, /include root/);
    }
    for (const binding of ['dbg_registers', 'keyboard', 'ccpu_host', 'address', 'redirector_async',
        'mouse_binding', 'vm_bridge', 'command_vm_capture', 'command_request', 'vm_continuation',
        'vm_io', 'vm_input', 'vm_notify', 'vm_wake', 'vm_ingress']) {
        const source = 'private/' + binding + '.c';
        accept(source, layout + 'mvdm_cpu_access.h');
        reject(source, cpu + 'c_main.h');
    }
    accept('private/termination.c', layout + 'host_context.h');
    reject('private/termination.c', 'src/mvdm-host/softpc.new/host/inc/host_def.h');

    for (const source of ['private/monitor.c', 'private/guest_threads.c']) {
        const header = layout + 'monitor_context.h';
        accept(source, header);
        reject(source, 'src/non-mvdm/base/win32/inc/basevdm.h');
        reject(source, 'src/mvdm-host/inc/doswow.h');
        reject(source, header, { include: 'src/non-mvdm/base/win32/inc' }, /include root/);
        reject(source, header, { include: 'src/mvdm-host/inc' }, /include root/);
    }

    const aliases = 'build/.ninja/msvc-x86-release/worker/shared/lib/include/win32';
    const lib = { owner: 'lib', include: aliases };
    const kvm = { owner: 'kvm', include: aliases };
    accept('base/input.c', 'src/lib/base/input.h', lib);
    accept('base/input.c', 'src/lib/base/keyboard_interface.h', kvm);
    accept('base/input.c', 'src/kvm/base/input_interface.h', kvm);
    reject('base/input.c', 'src/kvm/base/input_interface.h', lib);
    for (const owner of [lib, kvm]) {
        reject('base/input.c', aliases + '/other.h', owner);
        reject('base/input.c', aliases + '/lib/types/input_interface.h', owner);
        reject('base/input.c', layout + 'host_context.h', owner);
        reject('base/input.c', 'src/ntcon-exe/main.h', owner);
    }
    reject('private/address.c', layout + 'host_context.h', { include: aliases }, /include root/);
    const library = { owner: 'lib-win32' };
    accept('file/identity.c', 'src/lib-win32/file/identity_interface.h', library);
    for (const include of ['src/compat/include', 'src/compat/private', 'src/compat/private/wow32']) {
        reject('file/identity.c', 'src/lib-win32/file/identity_interface.h', { ...library, include }, /include root/);
    }
    reject('file/identity.c', 'src/compat/private/basemsg.h', library);
    reject('file/identity.c', 'test/support/process-hook/late_guard.h', library);
    for (const source of ['test/support/process-hook/late_patch.c', 'test/lib-win32/process-hook/fixture_staging.c',
        'test/lib-win32/pipe/transfer_observed.c', 'test/lib-win32/process-hook/helper_fixture.c',
            'test/integration/observation/win31_console_api_trace.c',
            'test/lib/base/win32/keyboard_decode_smoke.c', 'test/kvm/base/input_delivery_smoke.c']) {
        assert.throws(() => verifyBoundary('x64/hook', ['nthook64.dll'], () =>
            'cmake -P lib-win32-inputs.cmake\ncl /Foobserver.obj "' + repo + source + '"'), /test-only source/);
    }
    const address = 'private/address.c';
    for (const layer of ['common', 'frontend-base', 'ntvdm-exe']) reject(address, 'src/' + layer + '/private.h');
    reject(address, layout + 'host_context.h', { include: 'src/ntvdm-exe' }, /include root/);
    reject(address, layout + 'host_context.h', { prerequisite: 'src/ntvdm-exe/private.h' }, /build prerequisite/);
    assert(controls > 0);
});
