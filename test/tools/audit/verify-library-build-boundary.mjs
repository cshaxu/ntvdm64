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
    const page = 'wow/wow_page.c';
    const video = 'console/vga_text.c';
    accept(page, 'src/compat/guest-memory/mvdm_cpu_access_interface.h');
    reject(page, sdk + 'ntverp.h');
    reject(page, cpu + 'c_addr.h');
    accept(video, layout + 'mvdm_softpc_text_video.h');
    reject(video, 'src/mvdm-host/softpc.new/host/inc/nt_graph.h');
    reject(video, 'build/.ninja/msvc-x86-release/worker/generated/text_video_gfx.h');

    for (const source of ['base/launch_dispatch.c', 'base/launch_worker.c']) {
        accept(source, 'src/compat/base/base_transport_interface.h', { include: 'src/compat/include' });
        accept(source, 'src/compat/xp-abi/basemsg.h', { include: 'src/compat/xp-abi' });
        reject(source, 'src/non-mvdm/base/win32/inc/basemsg.h');
        reject(source, 'src/compat/base/base_transport_interface.h', { include: sdk }, /include root/);
    }
    reject('worker/host_context.c', 'src/mvdm-host/softpc.new/base/inc/xt.h');
    for (const source of ['wow/entries.c', 'wow/dispatch.c',
        'wow/wow_window.c', 'wow/handlers.c']) {
        const header = 'src/compat/wow/wow_task_entry_interface.h';
        accept(source, header, { include: 'src/compat/wow' });
        reject(source, 'src/mvdm-host/wow32/precomp.h');
        reject(source, header, { include: sdk }, /include root/);
    }
    for (const source of [
        'worker/dbg_registers.c', 'console/keyboard.c', 'worker/ccpu_host.c',
        'guest-memory/address.c', 'redirector/redirector_async.c', 'console/mouse_binding.c',
        'vm/vm_bridge.c', 'command/command_vm_capture.c', 'command/command_request.c',
        'vm/vm_continuation.c', 'vm/vm_io.c', 'vm/vm_input.c',
        'vm/vm_notify.c', 'vm/vm_wake.c', 'vm/vm_ingress.c',
    ]) {
        accept(source, 'src/compat/guest-memory/mvdm_cpu_access_interface.h');
        reject(source, cpu + 'c_main.h');
    }
    accept('worker/termination.c', layout + 'host_context.h');
    reject('worker/termination.c', 'src/mvdm-host/softpc.new/host/inc/host_def.h');

    for (const source of ['worker/monitor.c', 'runtime/guest_threads.c']) {
        const header = 'src/compat/worker/monitor_context_interface.h';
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
    reject('guest-memory/address.c', layout + 'host_context.h', { include: aliases }, /include root/);
    const library = { owner: 'lib-win32' };
    accept('file/identity.c', 'src/lib-win32/file/identity_interface.h', library);
    for (const include of ['src/compat/include', 'src/compat/xp-abi', 'src/compat/wow']) {
        reject('file/identity.c', 'src/lib-win32/file/identity_interface.h', { ...library, include }, /include root/);
    }
    reject('file/identity.c', 'src/compat/xp-abi/basemsg.h', library);
    reject('file/identity.c', 'test/support/process-hook/late_guard.h', library);
    for (const source of ['test/support/process-hook/late_patch.c', 'test/lib-win32/process-hook/fixture_staging.c',
        'test/lib-win32/pipe/transfer_observed.c', 'test/lib-win32/process-hook/helper_fixture.c',
            'test/integration/observation/win31_console_api_trace.c',
            'test/lib/base/win32/keyboard_decode_smoke.c', 'test/kvm/base/input_delivery_smoke.c']) {
        assert.throws(() => verifyBoundary('x64/hook', ['nthook64.dll'], () =>
            'cmake -P lib-win32-inputs.cmake\ncl /Foobserver.obj "' + repo + source + '"'), /test-only source/);
    }
    const address = 'guest-memory/address.c';
    for (const layer of ['common', 'frontend-base', 'ntvdm-exe']) reject(address, 'src/' + layer + '/private.h');
    reject(address, layout + 'host_context.h', { include: 'src/ntvdm-exe' }, /include root/);
    reject(address, layout + 'host_context.h', { prerequisite: 'src/ntvdm-exe/private.h' }, /build prerequisite/);
    assert(controls > 0);
});
