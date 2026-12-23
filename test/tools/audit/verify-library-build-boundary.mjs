import assert from 'node:assert/strict';
import fs from 'node:fs';
import test from 'node:test';
import { fileURLToPath } from 'node:url';
import { verifyBoundary } from '../../../tools/audit/verify-library-build-boundary.mjs';

const repo = fileURLToPath(new URL('../../../', import.meta.url)).replaceAll('\\', '/');
const object = 'obj/compat/probe.obj';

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

    const aliases = 'build/.ninja/msvc-x86-release/worker/nxvm-win32';
    const nxvm = { owner: 'lib-nxvm', include: aliases };
    accept('lib/base/input.c', 'src/lib-nxvm/lib/base/input.h', nxvm);
    reject('lib/base/input.c', aliases + '/other.h', nxvm);
    reject('lib/base/input.c', aliases + '/lib/types/input_interface.h', nxvm);
    reject('private/address.c', layout + 'host_context.h', { include: aliases }, /include root/);
    const library = { owner: 'lib-win32' };
    accept('file/identity.c', 'src/lib-win32/file/identity.h', library);
    for (const include of ['src/compat/include', 'src/compat/private', 'src/compat/private/wow32']) {
        reject('file/identity.c', 'src/lib-win32/file/identity.h', { ...library, include }, /include root/);
    }
    reject('file/identity.c', 'src/compat/private/basemsg.h', library);
    reject('file/identity.c', 'test/support/process-hook/late_guard.h', library);
    for (const source of ['test/support/process-hook/late_patch.c', 'test/lib-win32/process-hook/fixture_staging.c',
            'test/integration/observation/win31_console_api_trace.c']) {
        assert.throws(() => verifyBoundary('x64/hook', ['nthook64.dll'], () =>
            'cmake -P win32-inputs.cmake\ncl /Foobserver.obj "' + repo + source + '"'), /test-only source/);
    }
    const address = 'private/address.c';
    for (const layer of ['common', 'frontend-base', 'ntvdm-exe']) reject(address, 'src/' + layer + '/private.h');
    reject(address, layout + 'host_context.h', { include: 'src/ntvdm-exe' }, /include root/);
    reject(address, layout + 'host_context.h', { prerequisite: 'src/ntvdm-exe/private.h' }, /build prerequisite/);
    assert(controls > 0);
});
