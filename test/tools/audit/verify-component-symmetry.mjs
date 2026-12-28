import assert from 'node:assert/strict';
import test from 'node:test';
import { verifyComponentSymmetry as audit } from '../../../tools/audit/verify-component-symmetry.mjs';
import { snapshot as baseline } from '../../support/unit/component-snapshot.mjs';

// Exercise the real owner inventory and ABI bindings without editing the tree.
const parsed = new Map();
const verifyComponentSymmetry = snapshot => audit(snapshot, parsed);
const files = new Map(baseline);
const privateFile = 'src/lib-win32/file/detail.h';
const contract = 'src/lib-win32/file/public_interface.h';
const consumer = 'src/sample/client.c';
files.set(privateFile, 'static int lib_win32_file_detail(void);');
files.set(contract, 'int lib_win32_file_id(void);');
files.set(consumer, '#include <lib-win32/file/public_interface.h>');

// Collect disjoint edits at registration. Audit each snapshot once, retaining
// separate receipts and path-specific assertions for each family of faults.
function failureBatch() {
  const snapshot = new Map(files);
  let issues;
  return (name, arrange) => {
    const expected = new Map();
    arrange((file, source, fragment) => {
      assert.equal(snapshot.get(file), files.get(file), 'Conflicting fixture edits: ' + file);
      snapshot.set(file, source);
      expected.set(file, fragment);
    });
    test(name, () => {
      issues ??= verifyComponentSymmetry(snapshot);
      for (const [file, fragment] of expected)
        assert.ok(issues.some(issue => issue.startsWith(fragment) ||
          issue.startsWith(file + ': ') && issue.includes(fragment)), JSON.stringify({file, fragment, issues}));
    });
  };
}

// The same consumer, role declarations and build fragments have incompatible edits.
const testFailures = failureBatch();
const testInterfaces = failureBatch();
const testRegistrations = failureBatch();
const frontend = '#include "frontend-base/service_interface.h"';
const worker = '#include <worker-base/channel_interface.h>';

test('current owners, ABI bindings, public users, private tests and exact exclusions', () => {
  assert.deepEqual(verifyComponentSymmetry(baseline), []);
  const snapshot = new Map(files);
  snapshot.set('test/lib-win32/file/probe.c', '#include "lib-win32/file/detail.h"\nstatic void lib_win32_file_test_probe(void) {}');
  snapshot.set('src/mvdm-host/foreign.c', '#include "lib-win32/file/detail.h"');
  snapshot.set('src/lib/foreign.c', '#include "lib-win32/file/detail.h"');
  snapshot.set('tools/build/sample.cmake', 'fixture(example test/lib-win32/file/probe.c)');
  snapshot.set('src/compat/base/new_role.c', '#include <lib-win32/file/identity_interface.h>\nstatic void compat_base_open(void) {}');
  const workerImage = 'src/ntvdm-exe/package_layout.c';
  snapshot.set(workerImage, files.get(workerImage) + '\n' + frontend + '\n' + worker);
  assert.deepEqual(verifyComponentSymmetry(snapshot), []);
  snapshot.delete(contract);
  snapshot.delete('test/lib-win32/file/identity_test.c');
  snapshot.delete('test/mvdm-host/dbgdll/segment_notice_test.c');
  const missing = verifyComponentSymmetry(snapshot);
  assert.ok(missing.includes(consumer + ': unresolved include lib-win32/file/public_interface.h'));
  assert.ok(missing.includes('missing test source file/identity_test'));
  assert.ok(missing.includes('missing mirror test source test/mvdm-host/dbgdll/segment_notice_test.c'));
});

testFailures('owner paths, misplaced tests, casing collisions and filename spelling', expectFailure => {
  expectFailure('src/lib-win32/no-owner/probe.c', '', 'wrong owner');
  expectFailure('src/lib-win32/file/bad-name.c', '', 'wrong filename');
  expectFailure('src/lib-win32/file/probe_test.c', '', 'misplaced test');
  expectFailure('src/lib-win32/file/Detail.h', '', 'case collision');
  expectFailure(consumer, '#include "lib-win32/File/detail.h"', 'include casing');
});

testFailures('wrong module, test prefix and case on C declarations', expectFailure => {
  for (const [index, source] of [
    'int lib_win32_rpc_detail(void);',
    'static int lib_win32_file_Detail(int i) { return i; }',
    'typedef void (WINAPI *callback)(unsigned);',
    'typedef struct legacy { int local; } lib_win32_file_pair;',
    'static int detail[4];',
    'enum { LIB_WIN32_FILE_OK, legacy = 2 };',
    '#define lib_win32_file_wrong(x) (x)',
  ].entries()) expectFailure('src/lib-win32/file/detail_' + index + '.h', source, 'wrong symbol');
  expectFailure('test/lib-win32/file/helper.c', 'void lib_win32_file_probe(void);', 'wrong symbol');
});

testInterfaces('aliases, relative paths, implementation inclusion and interface wrappers cannot expose private code', expectFailure => {
  for (const [index, source] of [
    '#include "lib-win32/file/detail.h"',
    '#include "../lib-win32/file/./detail.h"',
    '#include <lib-win32/file/identity.c>',
    '#define A B\n#define B "lib-win32/file/detail.h"\n#include A',
    '#include /* comment */ "lib-win32\\file\\detail.h"',
  ].entries()) expectFailure('src/sample/client_' + index + '.c', source, 'private include');
  expectFailure(contract, '#include "detail.h"', 'private include');
  expectFailure(privateFile, '#include "../../sample/client.c"', 'outward include');
  expectFailure('src/lib-win32/file/production.h', '#include "../../../test/lib-win32/file/identity_test.c"', 'production imports test');
  expectFailure(consumer, '#include "lib-win32/process-hook/minhook/src/buffer.h"', 'private include');
});

testFailures('deleted tests, removed registrations and stale ABI exceptions fail', expectFailure => {
  expectFailure('test/lib-win32/pipe/orphan.c', '', 'missing test registration pipe/orphan');
  expectFailure('tools/build/wow32/crt-tests.cmake', '', 'missing test registration crt-compat/crt_compat_test');
  const path = 'test/lib-win32/CMakeLists.txt';
  expectFailure(path, files.get(path).replace('file/identity_test', ''), 'missing test registration file/identity_test');
  expectFailure('src/lib-win32/crt-compat/crt_compat.c', '', 'stale exception sprintf');
});

testFailures('compat owners use A contracts and reject legacy paths, private exports and unowned declarations', expectFailure => {
  const file = 'src/compat/base/new_role.c';
  expectFailure(file, '#include <lib-win32/file/detail.h>', 'private include');
  expectFailure('src/compat/base/unbound.c', 'int compat_vm_wrong_owner(void);', 'missing provider');
  expectFailure('src/compat/base/outer.c', '#include "common/base-srv/base_command_interface.h"', 'outward include');
  expectFailure('src/compat/private/obsolete.h', '', 'wrong owner');
  expectFailure('src/compat/include/legacy.h', '', 'wrong owner');
  expectFailure('src/compat/xp-abi/invented.h', '', 'wrong owner');
  expectFailure('src/compat/base/export_interface.h', '#include "launch_worker.c"', 'private include');
  expectFailure('test/compat/worker/extra.c', '', 'missing test registration worker/extra.c');
  expectFailure('src/compat/base/base_client_interface.h', '', 'stale exception BaseCheckVDM');
});

test('compat cases require native registrations and stable unique CTest identities', () => {
  const cmake = 'test/compat/CMakeLists.txt';
  // Keep missing and misdirected commands apart: the latter names the former's target.
  const snapshot = new Map(files);
  snapshot.set(cmake, files.get(cmake)
    .replace('compat.vm.text', 'compat.vm.ingress')
    .replace('add_test(NAME compat.vm.provider COMMAND compat-vm-provider-test)', '') +
    '\nadd_library(extra OBJECT src/ntvwm-exe/native_text.c ../integration/compat/vm_text_test.c)');
  const issues = verifyComponentSymmetry(snapshot);
  for (const owner of ['ntvwm-exe', 'integration'])
    assert.ok(issues.includes('outer input in compat unit ' + cmake + ': ' + owner), owner);
  assert.ok(issues.includes('invalid compat test identity compat.vm.ingress'));
  assert.ok(issues.includes('missing compat test registration compat-vm-provider-test'));
  snapshot.set(cmake, files.get(cmake)
    .replace('include(command/path_tests.cmake)', '')
    .replace('COMMAND compat-worker-termination-test', 'COMMAND compat-vm-provider-test'));
  const host = 'test/ntvdm-exe/softpc/CMakeLists.txt';
  snapshot.set(host, '');
  const missing = verifyComponentSymmetry(snapshot);
  assert.ok(missing.includes('missing compat test registration'));
  assert.ok(missing.includes('missing compat test registration compat-worker-termination-test'));
  assert.ok(missing.some(issue => issue.startsWith('missing host registration test/ntvdm-exe/softpc/mvdm_vm_executor_test.c')));
});

testRegistrations('mirror fixture names, profile roots and external bindings are distinct', expectFailure => {
  const cpu = 'test/mvdm-host/softpc-new/base/ccpu386/';
  expectFailure(cpu.replace('softpc-new', 'softpc.new') + 'sample.c', '', 'wrong mirror test owner');
  expectFailure(cpu + 'sample-test.c', '', 'wrong mirror test filename');
  expectFailure(cpu + 'sample.c', 'static int count;', 'wrong symbol count');
  expectFailure('test/non-mvdm/ds/netapi/rap/check.c', 'static int helper;', 'wrong symbol helper');
  expectFailure(cpu + 'outer.c', '#include "ntvdm-exe/session/session.h"', 'outward include');
  expectFailure(consumer, '#include "test/mvdm-host/dos/dos_service_test.c"', 'private mirror test include');
  expectFailure(cpu + 'ccpu_bios_width_test.c', 'int main(void) {}', 'stale exception');
});

testInterfaces('mirror registration includes direct targets, subcases and projected bodies', expectFailure => {
  expectFailure('test/mvdm-host/dos/CMakeLists.txt', '', 'missing mirror CTest dos');
  expectFailure('test/non-mvdm/ds/netapi/rap/unregistered.c', '', 'missing mirror test registration test/non-mvdm/ds/netapi/rap/unregistered.c');
});

testFailures('common requires D ownership, typed interfaces and exact client bindings', expectFailure => {
  expectFailure('src/common/base_srv/client.c', '', 'wrong owner');
  expectFailure('src/common/rpc/auth.h', '', 'unclassified common header');
  expectFailure('src/common/rpc/query.c', 'int common_protocol_bad(void);', 'missing provider');
  expectFailure('src/common/rpc/outer.c', '#include "ntvdm-exe/session/session.h"', 'outward include');
  expectFailure('src/sample/rpc.c', '#include <common/base-srv/base_rpc_client_internal.h>', 'private include');
  expectFailure('src/sample/missing.c', '#include "common/base_srv/scope.h"', 'unresolved include');
  expectFailure('src/common/rpc/memory_heap.c', '', 'stale exception MIDL_user_allocate');
  expectFailure('test/common/base-srv/client_fixture.h', 'int common_base_srv_unbound(void);', 'missing provider');
});

testFailures('common fixture profiles and IDL layouts remain synchronized', expectFailure => {
  expectFailure('test/common/codec/orphan_test.c', '', 'missing common test registration');
  expectFailure('tools/build/worker/units.cmake', '', 'missing common worker test');
  expectFailure('tools/build/native-family/monitor.cmake', '', 'missing native family test');
  expectFailure('tools/build/fixtures/CMakeLists.txt', '', 'missing common fixture');
  expectFailure('tools/build/hook/CMakeLists.txt', '', 'missing hook MIDL input');
  expectFailure('src/common/protocol/service.acf', '', 'invalid service layout import');
});

testInterfaces('frontend and worker compose through their own role interfaces only', expectFailure => {
  const channel = 'src/worker-base/channel_interface.h';
  expectFailure(channel, files.get(channel).replace('channel_open', 'io_open'), 'missing paired channel operation');
  const family = 'tools/build/native-family/frontend.cmake';
  expectFailure(family, files.get(family).replace('family_archive("frontend-base.lib"',
    'family_archive("frontend-base.lib" "obj/worker-base/channel.obj"'), 'peer object in frontend-base archive');
  expectFailure('src/worker-base/channel.c', frontend, 'invalid role dependency');
  expectFailure('src/frontend-base/service.c', worker, 'invalid role dependency');
  expectFailure('src/common/rpc/call_interface.h', worker, 'invalid role dependency');
  expectFailure('src/ntvwm-exe/roles.c', frontend, 'invalid role dependency');
  expectFailure('src/ntcon-exe/roles.c', worker, 'invalid role dependency');
  expectFailure('src/ntcon-exe/alias.c', '#define H "frontend-base/channel_internal.h"\n#include H', 'private include');
  expectFailure('src/frontend-base/service_interface.h', '#include "channel_internal.h"', 'private include');
  expectFailure('src/ntvdm-exe/roles.c', '#include "worker-base/connection.h"', 'unresolved include');
});

testRegistrations('both role archives retain paired channel tests and distinct service and input cases', expectFailure => {
  expectFailure('src/worker-base/channel.c', 'int frontend_base_channel_open(void);', 'wrong symbol');
  expectFailure('test/frontend-base/channel_test.c', 'static int frontend_base_probe;', 'missing provider');
  expectFailure('test/worker-base/input_watch_join_test.c', '', 'stale exception DeleteCriticalSection');
  expectFailure('test/frontend-base/extra_test.c', '', 'unregistered role test');
  expectFailure('src/worker-base/input/input_watch.c', '', 'wrong role owner');
  expectFailure('src/frontend-base/channel_interface.h', '', 'unclassified role source');
  expectFailure('tools/build/worker/units.cmake', '', 'missing worker role test');
  expectFailure('tools/build/native-family/frontend.cmake', '', 'missing family role test');
  expectFailure('tools/build/native-family/worker.cmake', '', 'missing family role source');
  expectFailure('tools/build/fixtures/CMakeLists.txt', '', 'missing worker-base channel fixture');
  expectFailure('tools/build/fixtures/window-tests.cmake', '', 'missing worker-base input join fixture');
});

test('host images require local declarations, legal owner paths and real fixture registrations', () => {
  const snapshot = new Map(files);
  const worker = 'tools/build/native-family/worker.cmake';
  snapshot.set(worker, snapshot.get(worker).replace('/Dntvwm_exe_capture_begin=', '/Dremoved_capture='));
  snapshot.set('src/ntmon-exe/stale.inc', '#define WRONG_CONSTANT 2\nint ntcon_exe_other(void);');
  snapshot.set('src/ntsrv-exe/opennt/legacy.h', '');
  snapshot.set('src/ntsrv-exe/service/include/Bad-Name.h', '#include "ntvdm-exe/session/session.h"');
  snapshot.set('test/nthook-dll/extra_test.c', 'int nthook_dll_undefined(void); int helper(void);');
  snapshot.set('src/run16-exe/main.c', '');
  snapshot.set('src/ntvdmd-dll/target.cmake', '');
  snapshot.delete('src/vjoy-dll/target.cmake');
  snapshot.delete('test/ntcon-exe/session_fixture.h');
  const issues = verifyComponentSymmetry(snapshot);
  for (const fragment of [
    'missing fixture call src/ntvwm-exe/presentation.c removed_capture',
    'wrong symbol WRONG_CONSTANT', 'wrong symbol ntcon_exe_other', 'missing host inclusion src/ntmon-exe/stale.inc',
    'src/ntsrv-exe/opennt/legacy.h: wrong host owner', 'wrong host filename', 'outward include of private host src/ntvdm-exe/session/session.h',
    'wrong symbol nthook_dll_undefined, missing provider', 'wrong symbol helper, expected nthook_dll_test_',
    'missing host registration test/nthook-dll/extra_test.c', 'stale exception wWinMain',
    'missing image assembly src/ntvdmd-dll', 'missing image assembly src/vjoy-dll',
    'stale exception for white-box include test/ntcon-exe/session_fixture.h',
  ]) assert.ok(issues.some(issue => issue.includes(fragment)), fragment);
});

test('legacy names are confined to exact ABI edges, frozen client tokens and provenance', () => {
  const snapshot = new Map(files);
  snapshot.set('src/common/rpc/OpEnNt_internal.h', '');
  snapshot.set('src/compat/runtime/sample.c', 'int compat_runtime_pOpenNT_support_teb;');
  snapshot.set('src/compat/include/thread_start_compat.h',
    files.get('src/compat/include/thread_start_compat.h') + '\nvoid opennt_create_void_cdecl_parameter_thread(void);');
  snapshot.set('test/integration/check.mjs', 'const file = "obj/opennt-base-client/x.obj";');
  snapshot.set('tools/build/extra.cmake', 'set(flags "/DOPENNT_ENVIRONMENT_ONLY")');
  snapshot.set('tools/build/probe.c', '#pragma comment(linker, "/alternatename:__imp__OpenNtLeak=other")');
  const def = 'tools/build/worker/private-exports.def';
  snapshot.set(def, files.get(def).replace('_compat_runtime_current_teb@0', '_opennt_support_current_teb@0'));
  const issues = verifyComponentSymmetry(snapshot);
  for (const fragment of ['legacy path src/common/rpc/OpEnNt_internal.h',
    'legacy name src/compat/runtime/sample.c', 'legacy name src/compat/include/thread_start_compat.h',
    'legacy name test/integration/check.mjs', 'legacy name tools/build/extra.cmake',
    'legacy name tools/build/probe.c', 'legacy name ' + def, 'missing private binding ' + def])
    assert.ok(issues.some(issue => issue.includes(fragment)), fragment);
});
