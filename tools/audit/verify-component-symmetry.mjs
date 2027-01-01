// Source ownership complements the configured compiler and registration checks.
import { existsSync, readdirSync, readFileSync } from 'node:fs';
import { posix as path } from 'node:path';
import { fileURLToPath } from 'node:url';

const root = fileURLToPath(new URL('../../', import.meta.url));
const compat = new Set('base server command console guest-fs guest-memory worker vm wow redirector runtime xp-abi'.split(' '));
const modules = new Set('crt-compat file handle pipe process-hook process-image process-launch process-observation rpc thread'.split(' '));
const common = new Set('base-srv codec guest-memory native-hook protocol rpc'.split(' '));
const hosts = new Set(('ntcon-exe nthook-dll ntmon-exe ntsrv-exe ntvdm-exe ntvdmd-dll ' +
  'ntvwm-exe run16-exe vdmredir-dll vjoy-dll wow32-dll').split(' '));
const hostModules = {
  'ntsrv-exe': ['service', 'transport'],
  'ntvdm-exe': ['command', 'debugger', 'frontend', 'monitor', 'redir', 'session', 'softpc', 'vdd', 'win32', 'wow'],
};
const owners = new Map([['lib-win32', modules], ['compat', compat], ['common', common]]);
// Each E role is a flat owner. Both implement a channel. Only the worker
// exposes it to consumers, and only the frontend provides a service.
const roles = new Map([
  ['frontend-base', ['channel', 'service']],
  ['worker-base', ['channel', 'input_watch']],
]);
function roleHeader(owner, unit) {
  return unit + (owner === 'frontend-base' && unit === 'channel' ? '_internal.h' : '_interface.h');
}
const vendor = 'src/lib-win32/process-hook/minhook/';
const excluded = /^(?:(?:src|test)\/(?:lib|kvm)|src\/(?:mvdm-(?:guest|host|templates)|non-mvdm))\//;
const mirrorTest = /^test\/(?:non-mvdm|mvdm-host)\//;
const testOwners = new Map();
for (const [layer, roots] of [
  ['mvdm-host', 'dbgdll dos dos/command dos/dem dpmi32 oemuni suballoc vdd/vjoy vdmredir wow32 wow32/i386 xms-486 ' +
    'softpc-new/host/inc softpc-new/host/src ' +
    'bios ccpu386 disks keymouse support system video'.split(' ').map(role => 'softpc-new/base/' + role).join(' ')],
  ['non-mvdm', 'base/ntos/rtl base/win32/client ds/netapi/netlib ds/netapi/rap ds/netapi/xactsrv windows/core/ntuser/client']
]) {
  for (const dir of roots.split(' ')) {
    const owner = dir.includes('/host/') ? 'host' : dir.startsWith('wow32/') ? 'wow32' : path.basename(dir);
    testOwners.set('test/' + layer + '/' + dir, owner);
  }
}
const hostFile = /^(src|test)\/[a-z0-9-]+-(?:dll|exe)\//;
const owned = /^(src|test)\/(?:lib-win32|compat|common|frontend-base|worker-base|[a-z0-9-]+-(?:dll|exe))\//;
const cSource = /\.(?:c|h|inc|cpp|hpp|cxx|inl|cc)$/i;
const stem = /^[a-z][a-z0-9]*(?:_[a-z0-9]+)*$/;

// Fixed names are scoped to their declarations and consumers. Mock aliases
// bind the included provider to the test double in that same translation unit.
const bindings = {
  'test/lib-win32/crt-compat/crt_compat_test.c': ['CRT test of wide variadic ABI', '_swprintf'],
  'src/lib-win32/crt-compat/crt_compat.c': ['CRT stdio ABI for mirrored callers', '_NO_CRT_STDIO_INLINE sprintf sscanf _swprintf'],
  'src/lib-win32/process-image/native_image.c': ['ntdll imports for native image inspection', 'NtQuerySection RtlNtStatusToDosErrorNoTeb'],
  'test/lib-win32/process-hook/cross_helper.c': ['DLL loader and cross_helper.def', 'DllMain Finish'],
  'test/lib-win32/process-hook/late_guard_race.c': ['Windows SDK header selection', 'WIN32_LEAN_AND_MEAN'],
};
// White-box MinHook tests and their private guard/patch fixtures.
const edges = {
  // Only these composition tests drive or substitute the private channel.
  'test/integration/ntcon/console_frame_failure_test.c': ['src/frontend-base/channel_internal.h'],
  'test/integration/ntcon/console_channel_lifetime_test.c': ['src/frontend-base/channel_internal.h'],
  'test/integration/native-console/frontend_scope_lifetime_test.c': ['src/frontend-base/channel_internal.h'],
  'test/worker-base/input_watch_join_test.c': ['test/support/thread_join_fixture.h'],
  'test/compat/worker/softpc_observer_error_test.c': ['test/support/unit/trace_sink.h'],
  'test/compat/wow/registration_trace_error_fixture.c': ['test/support/unit/trace_sink.h'],
  // These CPU tests exercise the worker-owned session and guest-memory bridge.
  'test/mvdm-host/softpc-new/base/ccpu386/ccpu_spc486_test.c': [
    'src/ntvdm-exe/session/session.h', 'src/ntvdm-exe/softpc/mvdm_softpc_guest_memory.h'],
  'test/mvdm-host/softpc-new/base/ccpu386/ccpu_stack_transition_test.c': ['src/ntvdm-exe/session/session.h'],
  'test/mvdm-host/softpc-new/base/ccpu386/guest_memory_coordination_test.c': [
    'src/ntvdm-exe/softpc/mvdm_softpc_guest_memory.h'],
  // Integration doubles exercise the internal client connection and launch mapping.
  'test/integration/base_client_rpc_first_test.c': ['src/common/base-srv/base_rpc_client_internal.h',
    'src/common/base-srv/base_rpc_client_core.c', 'src/common/base-srv/base_rpc_client_launch.c'],
  'test/integration/observation/ntvdm_command_client_diagnostic.c': ['src/common/base-srv/base_rpc_client_launch.c'],
  // Integration-only fault injection at the actual production call site.
  'test/integration/ntsrv/original_server_lifecycle.c': ['src/compat/base/launch_worker.c'],
  'test/compat/console/console_input_batch_test.c': ['src/compat/console/pc_input.c'],
  'test/integration/observation/setup_raw_guard.c': ['src/compat/guest-fs/guest_fs.c'],
  'test/compat/console/publication_join_test.c': ['test/support/thread_join_fixture.h'],
  'test/integration/observation/win31_console_api_trace.c': [vendor + 'src/buffer.h'],
  'test/support/process-hook/late_patch.c': [vendor + 'src/buffer.h', vendor + 'src/trampoline.h'],
  'test/lib-win32/process-hook/late_guard_race.c': ['test/support/process-hook/late_guard.h'],
  'test/lib-win32/process-hook/link.c': ['test/support/process-hook/late_patch.h'],
};
const mocks = {
  'file/output_test.c': 'CreateFileW WriteFile FlushFileBuffers CloseHandle DeleteFileW',
  'pipe/pipe_pair_test.c': 'CreateFileW',
  'thread/thread_test.c': 'HeapAlloc HeapFree CreateThread',
  'rpc/async_call_test.c': 'GetTickCount64 RpcAsyncInitializeHandle CreateEventW WaitForMultipleObjects WaitForSingleObject RpcAsyncCancelCall RpcAsyncCompleteCall CloseHandle RaiseFailFastException',
  'process-launch/child_test.c': 'ResumeThread TerminateProcess WaitForSingleObject OutputDebugStringW CloseHandle SetLastError GetLastError',
  'process-image/access_test.c': 'GetModuleHandleExW LoadLibraryExW FindResourceW SizeofResource LockResource LoadResource FreeLibrary IsWow64Process2',
  'pipe/observed_interface.h': 'ReadFile WriteFile GetOverlappedResult',
  'pipe/pipe_transfer_test.c': 'GetLastError WaitForSingleObject ResetEvent ReadFile WriteFile WaitForMultipleObjects CancelIoEx GetOverlappedResult',
  'process-hook/helper_fixture.c': 'GetModuleFileNameW GetSystemDirectoryW GetSystemWow64DirectoryW GetCommandLineW',
  'process-launch/attributes_test.c': 'InitializeProcThreadAttributeList UpdateProcThreadAttribute DeleteProcThreadAttributeList HeapAlloc HeapFree GetLastError',
  'process-observation/console_members_test.c': 'HeapAlloc HeapFree GetConsoleProcessList',
  'process-observation/observation_failure_test.c': 'GetProcessTimes GetProcAddress GetModuleHandleW RegisterWaitForSingleObject UnregisterWaitEx SetEvent DuplicateHandle GetCurrentProcess',
  'rpc/local_binding_test.c': 'RpcStringBindingComposeW RpcBindingFromStringBindingW RpcBindingSetAuthInfoW RpcBindingFree RpcStringFreeW',
  'rpc/peer_test.c': 'RpcServerInqCallAttributesW GetProcessId WaitForSingleObject',
};
for (const [file, names] of Object.entries(mocks)) bindings['test/lib-win32/' + file] = ['SDK mock', names];
bindings['test/worker-base/input_watch_join_test.c'] = ['SDK mock', 'DeleteCriticalSection'];

// Mirror includes and forced ABI headers have fixed spellings. A pinned
// filename is an interface, not a blanket exception for its declarations.
function ledger(name, header) {
  const rows = readFileSync(root + 'tools/audit/' + name + '.csv', 'utf8').trimEnd().split(/\r?\n/);
  if (rows.shift() !== header) throw Error('Wrong ledger header ' + name);
  return rows.map(row => {
    const fields = row.split(',');
    if (fields.length !== header.split(',').length || fields.some(value => !value.trim()))
      throw Error('Malformed binding ' + row);
    return fields;
  });
}
const fixed = new Map();
// Multiple fixed headers can belong to the same mirror translation unit.
const consumers = new Map();
for (const [file, module, consumer] of ledger('compat-interfaces', 'file,module,consumer')) {
  if (!compat.has(module) || fixed.has(file) || !/^src\/compat\/(?:include|xp-abi)\//.test(file))
    throw Error('Invalid fixed header ' + file);
  fixed.set(file, module);
  if (!consumers.has(consumer)) consumers.set(consumer, readFileSync(root + consumer, 'utf8').toLowerCase());
  if (!consumers.get(consumer).includes(path.basename(file).toLowerCase())) throw Error('Stale header consumer ' + consumer);
}
consumers.clear();
const reserved = new Map();
for (const [file, provider, reason] of ledger('host-test-imports', 'file,provider,reason')) {
  if (!file.startsWith('test/') || !hostFile.test(file) && !hostFile.test(provider) || edges[file]?.includes(provider))
    throw Error('Invalid host test edge ' + file + ' ' + provider + ' ' + reason);
  (edges[file] ??= []).push(provider);
}
for (const name of ['compat-bindings', 'compat-test-bindings', 'mirror-test-bindings', 'common-bindings', 'host-bindings']) {
  for (const [file, names, consumer, reason] of ledger(name, 'file,name,consumer,reason')) {
    if (name === 'host-bindings' && !['MSVC CRT', 'Windows SDK'].includes(consumer) && !existsSync(root + consumer))
      throw Error('Missing binding consumer ' + consumer);
    if (name === 'host-bindings' ? !hostFile.test(file) :
        name === 'common-bindings' ? !/^(src|test)\/common\//.test(file) :
        name === 'mirror-test-bindings' ? !mirrorTest.test(file) :
        !file.startsWith((name === 'compat-bindings' ? 'src' : 'test') + '/compat/')) throw Error('Wrong binding owner ' + file);
    if (!reserved.has(file)) reserved.set(file, new Map());
    for (const symbol of names.split(' ')) {
      if (!/^[A-Za-z_]\w*$/.test(symbol) || reserved.get(file).has(symbol)) throw Error('Invalid binding ' + file + ' ' + symbol);
      reserved.get(file).set(symbol, reason + ' for ' + consumer);
    }
  }
}

export function componentSources(record) {
  const files = new Map();
  function visit(dir) {
    for (const entry of readdirSync(root + dir, { withFileTypes: true })) {
      const file = dir + '/' + entry.name;
      if (excluded.test(file + '/') || /^tools\/(?:historical|opennt)\//.test(file + '/')) continue;
      if (entry.isDirectory()) visit(file);
      else if (owned.test(file.toLowerCase()) || mirrorTest.test(file.toLowerCase()) || cSource.test(file) ||
          /(?:CMakeLists\.txt|\.(?:cmake|cmd|bat|ps1|m?js|cjs|csv|def|idl|acf|rc|asm|in|py))$/i.test(file) ||
          /opennt/i.test(file)) {
        const bytes = file.startsWith(vendor) ? '' : readFileSync(root + file);
        record?.(file, bytes);
        files.set(file, bytes.toString('utf8'));
      }
    }
  }
  visit('src');
  visit('test');
  visit('tools');
  return files;
}

function declarations(code, check) {
  // Keep file-scope signatures, not calls, fields, parameters or local names.
  const body = code.replace(/^\s*#.*$/gm, '').replace(/"(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*'/g, ' ');
  let depth = 0, statement = '';
  for (const [token] of body.matchAll(/[^{};]+|[{};]/g)) {
    // A projected include may open a block closed in its owner.
    if (token === '}') { if (depth) --depth; continue; }
    if (token === '{') {
      if (depth++) continue;
      const tag = statement.match(/\b(struct|union|enum)\s*(\w+)?\s*$/);
      if (tag?.[2]) check(tag[2]);
      if (tag || statement.includes('=')) continue;
    } else if (depth) continue;
    else if (token !== ';') { statement += token; continue; }
    // Parentheses distinguish parameter separators from simple variable lists.
    if (!statement.includes('(') && statement.includes(',')) {
      const first = statement.match(/^\s*[\w\s*]+\b(\w+)\s*,/);
      if (first) check(first[1]);
      for (const [, name] of statement.matchAll(/,\s*\**\s*(\w+)\s*(?==|,|$)/g)) check(name);
    }
    const head = statement.replace(/\[[^\]]*\]/g, '').split('=')[0].replace(/\b__declspec\s*\([^)]*\)/g, '').trim();
    const callback = head.match(/^[^(]*\(\s*(?:WINAPI|CALLBACK|NTAPI|__cdecl|__stdcall)?\s*\*\s*(\w+)\s*\)/);
    if (callback) for (const [, name] of head.matchAll(/\)\s*,\s*\(\s*\*\s*(\w+)\s*\)/g)) check(name);
    const name = callback?.[1] ?? head.match(/\b(\w+)\s*\(/)?.[1] ?? head.match(/\b(\w+)\s*(?:\[[^\]]*\]\s*)*$/)?.[1];
    if (name && /^[A-Za-z_]/.test(name) && !/^(?:void|enum|C_ASSERT|_Static_assert|sizeof|FIELD_OFFSET)$/.test(name) && !/^(?:typedef\s+)?(?:struct|union|enum)$/.test(head)) check(name);
    statement = '';
  }
  for (const [, list] of body.matchAll(/\benum\s*\w*\s*\{([^}]*)\}/g))
    for (const [, name] of list.matchAll(/(?:^|,)\s*(\w+)/g)) check(name, true);
}

function symbols(file, code, report, contracts, peers) {
  const [tree, layer, owner] = file.split('/');
  const module = fixed.get(file) ?? testOwners.get(path.dirname(file)) ?? owner;
  const ownerPrefix = (roles.has(layer) || hosts.has(layer) ? layer : layer + '_' + module).replaceAll('-', '_') + '_';
  const prefix = ownerPrefix + (tree === 'test' ? 'test_' : '');
  const pending = new Map(reserved.get(file));
  const [reason, names] = bindings[file] ?? [];
  const unused = new Set(names?.split(' '));
  function check(name, upper = false, value = '') {
    if (!upper && tree === 'test' && /\.c(?:\.in)?$/.test(file) && /^(?:main|wmain)$/.test(name)) return;
    if (!upper && hosts.has(layer)) {
      if (tree === 'test' && (name.startsWith(ownerPrefix) && !name.startsWith(prefix) ||
          /^(?:common|lib_win32|compat|frontend_base|worker_base)_/.test(name))) {
        peers.push({file, name});
        return;
      }
      if (tree === 'src') contracts.add(name);
    }
    if (!upper && tree === 'src' && layer === 'lib-win32' && name.startsWith(prefix)) contracts.add(name);
    if (reserved.get(file)?.has(name)) {
      pending.delete(name);
      return;
    }
    if (unused.has(name) && (reason === 'SDK mock' ? upper && value.startsWith(prefix) : upper === /^[A-Z0-9_]+$/.test(name))) {
      unused.delete(name);
      return;
    }
    if (!upper && (layer === 'compat' || layer === 'common') && name.startsWith(layer + '_')) {
      if (!name.startsWith(prefix)) {
        peers.push({file, name});
        return;
      }
      if (tree === 'src') contracts.add(name);
    }
    if (!upper && roles.has(layer)) {
      if (tree === 'test' && (name.startsWith('common_base_srv_client_') ||
          name.startsWith(ownerPrefix) && !name.startsWith(prefix))) {
        peers.push({file, name});
        return;
      }
      if (tree === 'src' && file.endsWith('.h')) contracts.add(name);
    }
    const lower = upper ? name.toLowerCase() : name;
    if (!lower.startsWith(prefix) || !stem.test(lower.slice(prefix.length)) || (upper && name !== name.toUpperCase()))
      report('wrong symbol ' + name + ', expected ' + (upper ? prefix.toUpperCase() : prefix));
  }
  const defined = new Set();
  for (const [, name, value] of code.matchAll(/^\s*#\s*define\s+(\w+)[ \t]*(\w*)/gm)) {
    check(name, true, value);
    defined.add(name);
  }
  // Separate MIDL directives and token-pasted client doubles from the
  // following declaration, which otherwise shares their first semicolon.
  if (layer === 'common' || hosts.has(layer)) code = code.replace(/^extern "C" \{$/gm, '');
  if (layer === 'common') {
    code = code.replace(/^cpp_quote\(.*\)$/gm, '').replace(
      /^COMMON_BASE_SRV_TEST_(?:NO_OUTPUT|EVENT_CALL)\((\w+)\)$/gm, 'error_status_t Client_$1(void);');
  }
  declarations(code, (name, upper) => {
    // A function-like macro may emit several definitions in a row.
    if (!defined.has(name)) check(name, upper);
  });
  for (const [symbol, why] of pending) report('stale exception ' + symbol + ' (' + why + ')');
  for (const name of unused) report('stale exception ' + name + ' (' + reason + ')');
}

function references(file, code) {
  const entries = [];
  const definitions = new Map();
  for (const [, key, value] of code.matchAll(/^\s*#\s*define\s+(\w+)[ \t]+(.+)/gm)) definitions.set(key, value.trim());
  for (const [, arg] of code.matchAll(/^\s*#\s*include[ \t]*(.+)/gm)) {
    let operand = arg.trim();
    const seen = new Set();
    while (definitions.has(operand) && !seen.has(operand)) {
      seen.add(operand);
      operand = definitions.get(operand);
    }
    const ref = operand.match(/^[<"]([^">]+)[">]/)?.[1]?.replaceAll('\\', '/');
    if (!ref) {
      if (owned.test(file)) entries.push({operand});
      continue;
    }
    const roots = operand.startsWith('"') ? [path.dirname(file), 'src', 'test', ''] : ['src', 'test', ''];
    if (file.split('/')[1] === 'ntsrv-exe') roots.push('src/ntsrv-exe/service');
    if (hostFile.test(file) && file.startsWith('test/')) roots.push(path.dirname(file.replace(/^test\//, 'src/')));
    if (!ref.includes('/')) roots.push('src/compat/include', 'src/compat/xp-abi', 'src/compat/xp-abi/abi');
    entries.push({operand, ref, choices: roots.map(root => path.join(root, ref))});
  }
  return entries;
}

function imports(file, entries, paths, report, generated, included) {
  const unused = new Set(edges[file]);
  for (const {operand, ref, choices} of entries) {
    if (!ref) { report('unresolved include ' + operand); continue; }
    const target = choices.find(item => paths.has(item.toLowerCase()));
    if (!target) {
      if (hostFile.test(file)) {
        if (/^(lib|kvm)\/.+_interface\.h$/.test(ref) || generated.has(ref)) continue;
        if (file === 'test/ntcon-exe/frontend_window_library_test.c' &&
            ['lib/window/win32/presentation.h', 'kvm/window/render.h'].includes(ref)) continue;
        if (file === 'src/ntsrv-exe/main.c' && ref === 'service.h') continue;
        if (file === 'src/wow32-dll/wow_task_termination.c' && ref === 'precomp.h') continue;
      }
      if (file === 'test/common/rpc/interface_classification_test.c' && ref === 'rpc_management.h') continue;
      if (file.startsWith('src/common/rpc/') && (ref === 'service.h' || ref === 'rpc_management.h')) continue;
      if (file.startsWith('test/compat/') && generated.has(ref)) continue;
      // Startup diagnostic uses the fixed WOW32 precompiled declaration header.
      if (file === 'test/compat/wow/wow_shell_exception_provider.c' && ref === 'precomp.h') continue;
      if (file === 'src/compat/xp-abi/abi/nt_vdd.h' && ref === 'um/nt_vdd.h') continue;
      if (file.startsWith('src/compat/') && /^lib\/.+_interface\.h$/.test(ref)) continue;
      // The gdpvar assembly header belongs to the generated C2 consuming unit.
      if (file === 'src/compat/xp-abi/gdpvar.h' && ref === 'mvdm-host/softpc.new/base/cvidc/gdpvar.h') continue;
      if (choices.some(item => owned.test(item.toLowerCase())) && /(?:lib-win32|compat|common|frontend-base|worker-base|[\w-]+-(?:dll|exe))\//i.test(ref) ||
          owned.test(file) && (ref.includes('/') || operand.startsWith('"'))) report('unresolved include ' + ref);
      continue;
    }
    const actual = paths.get(target.toLowerCase());
    if (mirrorTest.test(actual) && path.dirname(file) !== path.dirname(actual)) {
      report('private mirror test include ' + actual);
      continue;
    }
    if (mirrorTest.test(file) && !owned.test(actual)) {
      if (target !== actual) report('include casing ' + ref);
      if (path.dirname(file) !== path.dirname(actual) && !actual.startsWith('test/support/') &&
          !unused.delete(actual)) report('outward include ' + actual);
      continue;
    }
    if (!owned.test(file) && !owned.test(actual)) continue;
    if (target !== actual) report('include casing ' + ref);
    const [tree, layer, module] = file.split('/');
    const [, provider, role] = actual.split('/');
    if (tree === 'src' && actual.startsWith('test/')) report('production imports test ' + actual);
    if (unused.delete(actual)) continue;
    if (roles.has(provider) && layer !== provider &&
        (owned.test(file) && !hosts.has(layer) || mirrorTest.test(file) || tree === 'src' && layer !== 'ntvdm-exe' &&
          layer !== (provider === 'frontend-base' ? 'ntcon-exe' : 'ntvwm-exe'))) {
      report('invalid role dependency ' + actual);
    } else if (hosts.has(provider)) {
      if (layer !== provider) report('outward include of private host ' + actual);
      else if (tree === 'src') included.add(actual);
    } else if (!owned.test(actual) || layer === 'lib-win32' && provider !== layer ||
        (layer === 'compat' || mirrorTest.test(file)) && provider === 'common') {
      report('outward include ' + actual);
    } else if (layer !== provider || !roles.has(layer) && module !== role || file.endsWith('_interface.h') || fixed.has(file)) {
      if (!fixed.has(actual) && (!actual.endsWith('_interface.h') || actual.startsWith(vendor))) report('private include ' + actual);
    }
  }
  for (const target of unused) report('stale exception for white-box include ' + target);
}

function registrations(files, failures) {
  const cmake = (files.get('test/lib-win32/CMakeLists.txt') ?? '').replace(/#.*/g, '');
  const cases = [...cmake.matchAll(/(?:set\(|list\(APPEND )component_fixtures\s+([^)]+)/g)]
    .flatMap(([, roles]) => roles.trim().split(/\s+/));
  const hooks = cmake.match(/foreach\(fixture\s+(?!IN )([^)]+)\)/)?.[1].trim().split(/\s+/) ?? [];
  cases.push(...hooks.map(role => 'process-hook/' + role));
  const names = new Set(cases);
  for (const [file, text] of files) {
    if (file.startsWith('tools/build/'))
      for (const [, role] of text.replace(/#.*/g, '').matchAll(/test\/lib-win32\/([\w-]+\/\w+)\.c\b/g)) names.add(role);
  }
  const portable = files.get('test/lib-win32/process-hook/CMakeLists.txt') ?? '';
  if (new Set(cases).size !== cases.length || (cmake.match(/add_test\(NAME \$\{case\} COMMAND \$\{name\}/g) ?? []).length !== 3 ||
      !cmake.includes('add_test(NAME lib-win32.process-hook.late_guard_race '))
    failures.push('duplicate or missing test registration');
  for (const file of files.keys()) {
    if (!file.startsWith('test/lib-win32/') || !file.endsWith('.c')) continue;
    const role = file.slice('test/lib-win32/'.length, -2);
    if (names.delete(role) || cmake.includes(role + '.c')) continue;
    if (role === 'process-hook/fixture_staging' && portable.replace(/#.*/g, '').includes('fixture_staging.c')) continue;
    failures.push('missing test registration ' + role);
  }
  for (const role of names) failures.push('missing test source ' + role);
}

// B fixtures live in CTest and native object graphs. Expand the profiles
// from the manifests before checking names and source membership.
function compatRegistrations(files, failures) {
  const graph = [], sources = new Set(), cases = new Set(), commands = new Set();
  for (let [file, code] of files) {
    if (!file.startsWith('tools/build/') && !file.startsWith('test/compat/')) continue;
    if (!/(CMakeLists\.txt|\.cmake)$/.test(file)) continue;
    code = code.replace(/#.*/g, '');
    if (!file.startsWith('test/compat/')) {
      for (const [, name] of code.matchAll(/set\(probe compat\/([\w-]+\/\w+\.c)\)/g)) sources.add(name);
      if (code.includes('set(folder test/compat/wow)') && code.includes('kind STREQUAL "embedding_root"'))
        sources.add('wow/wow_embedding_root_test.c');
      for (const [, name] of code.matchAll(/test\/compat\/([\w-]+\/\w+\.c)\b/g)) sources.add(name);
      for (const [, name] of code.matchAll(/^(?:worker_)?base_contract\([^)]*?\b([\w-]+\/\w+\.c)\b/gm)) sources.add(name);
      continue;
    }
    for (const [, owner] of code.matchAll(/(?:\b(?:src|test)|\.\.)\/([\w-]+)\//g))
      if (hosts.has(owner) || roles.has(owner) || owner === 'common' || owner === 'integration')
        failures.push('outer input in compat unit ' + file + ': ' + owner);
    code = code.replace(/foreach\(profile IN ITEMS ([^)]+)\)([\s\S]*?)endforeach\(\)/g,
      (_, values, body) => values.trim().split(/\s+/).map(value => {
        const expanded = body.replaceAll('${profile}', value);
        const target = expanded.match(/set\(target "([\w-]+)"\)/);
        return target ? expanded.replaceAll('${target}', target[1]) : expanded;
      }).join('\n'));
    graph.push(code);
    for (const [, name, command] of code.matchAll(/add_test\(NAME\s+"?([^"\s]+)"?\s+COMMAND\s+([^)]+)/g)) {
      const image = command.match(/\$<TARGET_FILE:([\w-]+)>/) ?? command.match(/^([\w-]+)/);
      if (image) commands.add(image[1]);
      const [component, module, role, extra] = name.split('.');
      if (component !== 'compat' || !compat.has(module) || !/^[a-z][a-z0-9_-]*$/.test(role ?? '') || extra || cases.has(name))
        failures.push('invalid compat test identity ' + name);
      cases.add(name);
    }
  }
  const built = graph.join('\n');
  if (!built.includes('include(command/path_tests.cmake)') ||
      !cases.has('compat.guest-fs.application_lookup') || !cases.has('compat.guest-fs.drive_boundary') ||
      !cases.has('compat.command.guest_launch')) failures.push('missing compat test registration');
  for (const [, target] of built.matchAll(/add_executable\(([\w-]+)/g))
    if (!commands.has(target)) failures.push('missing compat test registration ' + target);
  for (const file of files.keys()) {
    if (!file.startsWith('test/compat/') || !file.endsWith('.c')) continue;
    const name = file.slice('test/compat/'.length);
    if (!sources.delete(name) && !built.includes(name)) failures.push('missing test registration ' + name);
  }
  for (const name of sources) failures.push('missing test source ' + name);
}

// Mirror tests can be standalone CTest targets or native fixture inputs.
// For CMake loops require both the template and the selected role.
function mirrorRegistrations(files, failures) {
  const graph = [...files].filter(([file]) => /(?:CMakeLists\.txt|\.cmake)$/.test(file))
    .map(([, code]) => code.replace(/#.*/g, '')).join('\n');
  for (const [, file] of graph.matchAll(/\b(test\/(?:mvdm-host|non-mvdm)\/[\w./-]+\.c(?:\.in)?)\b/g))
    if (!files.has(file)) failures.push('missing mirror test source ' + file);
  const templates = [...graph.matchAll(/(\w*)\$\{\w+\}(\w+)\.c\b/g)];
  const included = new Set();
  for (const [file, source] of files) {
    if (!mirrorTest.test(file)) continue;
    for (const [, name] of source.matchAll(/^\s*#\s*include\s+"(\w+\.c)"/gm))
      included.add(path.join(path.dirname(file), name));
  }
  for (const file of files.keys()) {
    if (!mirrorTest.test(file) || !file.endsWith('.c') || included.has(file)) continue;
    const role = path.basename(file, '.c');
    if (graph.includes(role + '.c') || graph.includes('|' + role + '|')) continue;
    const registered = templates.some(([, start, end]) => {
      if (!role.startsWith(start) || !role.endsWith(end)) return false;
      const key = role.slice(start.length, role.length - end.length);
      return key && new RegExp('\\b' + key + '\\b').test(graph);
    });
    if (!registered) failures.push('missing mirror test registration ' + file);
  }
  for (const [owner, id] of [['softpc-new/base/ccpu386', 'ccpu386.bios_width'], ['dos', 'dos.${scenario}']]) {
    const body = files.get('test/mvdm-host/' + owner + '/CMakeLists.txt') ?? '';
    if (!body.includes('add_test(NAME mvdm-host.' + id + ' COMMAND mvdm-host-') ||
        owner === 'dos' && !body.includes('environment-pages environment-replay handle-pages'))
      failures.push('missing mirror CTest ' + owner);
  }
}

// D tests are registered in the standalone fixture and host object graphs.
function commonRegistrations(files, failures) {
  const build = file => (files.get('tools/build/' + file) ?? '').replace(/#.*/g, '');
  const worker = build('worker/units.cmake');
  const standalone = build('fixtures/CMakeLists.txt');
  const tests = new Set(['native-hook/packet', 'codec/native_launch', 'base-srv/base_command',
    'base-srv/frontend_client', 'base-srv/native_command', 'base-srv/native_submit', 'base-srv/worker_control',
    'rpc/management', 'rpc/interface_query', 'rpc/interface_classification']);
  for (const module of common) {
    if (![...files.keys()].some(file => file.startsWith('src/common/' + module + '/') && file.endsWith('_interface.h')))
      failures.push('missing common interface ' + module);
  }
  for (const file of files.keys()) {
    if (file.startsWith('test/common/') && file.endsWith('.c') &&
        (!file.endsWith('_test.c') || !tests.has(file.slice('test/common/'.length, -7))))
      failures.push('missing common test registration ' + file);
  }
  for (const role of tests) {
    const source = 'test/common/' + role + '_test.c';
    const target = 'common-' + role.replace(/[/_]/g, '-');
    if (!files.has(source)) failures.push('missing common test source ' + source);
    if (/^(codec|native-hook)\//.test(role)) {
      if (!standalone.includes('fixture(' + target + ' CL ' + source + ' '))
        failures.push('missing common fixture ' + target);
      continue;
    }
    const image = '"' + target + '-test.exe"';
    if (!worker.includes('/' + source + '"') || !worker.includes('worker_link(' + image) ||
        ![...worker.matchAll(/worker_group\("common-[^)]*\)/g)].some(([group]) => group.includes(image)))
      failures.push('missing common worker test ' + target);
    const family = {'rpc/management': 'monitor', 'base-srv/worker_control': 'worker'}[role];
    if (family) {
      const graph = build('native-family/' + family + '.cmake');
      if (!graph.includes('/' + source + '"') || !graph.includes('family_image(' + image))
        failures.push('missing native family test ' + target);
    }
  }
  // Keep both MIDL passes on the same protocol root and import the C layout.
  const protocol = 'src/common/protocol/';
  for (const unit of ['worker', 'native-family', 'hook']) {
    const graph = build(unit + '/CMakeLists.txt');
    for (const name of unit === 'hook' ? ['service'] : ['service', 'rpc_management']) {
      for (const suffix of ['.idl', '.acf']) {
        const file = protocol + name + suffix;
        if (!files.has(file) || !graph.includes('/' + file + '"')) failures.push('missing ' + unit + ' MIDL input ' + file);
      }
    }
    if (!graph.includes('/' + protocol + 'vdm_protocol_interface.h"')) failures.push('missing MIDL layout dependency ' + unit);
  }
  if (!files.get(protocol + 'service.idl')?.includes('#include "vdm_protocol_interface.h"') ||
      !files.get(protocol + 'service.acf')?.includes('#include "service.idl"')) failures.push('invalid service layout import');
}

function roleRegistrations(files, failures, contracts) {
  const graph = name => (files.get('tools/build/' + name) ?? '').replace(/#.*/g, '');
  const worker = graph('worker/units.cmake');
  for (const [owner, units] of roles) {
    const frontend = owner === 'frontend-base';
    const native = graph('native-family/' + (frontend ? 'frontend' : 'worker') + '.cmake');
    const peer = frontend ? 'worker-base' : 'frontend-base';
    for (const action of ['open', 'close']) {
      const name = owner.replace('-', '_') + '_channel_' + action;
      if (!contracts.has(name)) failures.push('missing paired channel operation ' + name);
    }
    for (const unit of units) {
      const source = 'src/' + owner + '/' + unit;
      const header = 'src/' + owner + '/' + roleHeader(owner, unit);
      if (!files.has(header)) failures.push('missing role contract ' + header);
      const test = 'test/' + owner + '/' + unit + '_test.c';
      if (!files.has(test)) failures.push('missing role test ' + test);
      const image = owner + '-' + unit.replaceAll('_', '-') + '-test.exe';
      for (const [kind, code] of [['worker', worker], ['family', native]]) {
        const object = '"obj/' + owner + '/' + unit + '.obj"';
        const members = code.split(kind + '_archive("' + owner + '.lib"')[1]?.split(')')[0] ?? '';
        if (members.includes('obj/' + peer + '/')) failures.push('peer object in ' + owner + ' archive');
        if (!files.has(source + '.c') || !code.includes(kind + '_unit(' + object + ' "${NTVDM_REPO}/' + source + '.c"') ||
            !members.includes(object))
          failures.push('missing ' + kind + ' role source ' + source);
        if (!frontend && (kind === 'family' || unit === 'channel')) continue;
        if (!code.includes('/' + test + '"') || !code.includes(kind + (kind === 'family' ? '_image("' : '_link("') + image + '"') ||
            frontend && !code.split('frontend-base-unit-fixtures')[1]?.split(')')[0].includes(image))
          failures.push('missing ' + kind + ' role test ' + test);
      }
    }
  }
  if (!graph('fixtures/CMakeLists.txt').includes('fixture(worker-base-channel CL test/worker-base/channel_test.c src/worker-base/channel.c)'))
    failures.push('missing worker-base channel fixture');
  const join = graph('fixtures/window-tests.cmake');
  if (!files.has('test/worker-base/input_watch_join_test.c') ||
      !join.includes('fixture(worker-base-input-watch-join CL test/worker-base/input_watch_join_test.c)') ||
      !join.split('add_custom_target(thread-join-units')[1]?.split(')')[0].includes('worker-base-input-watch-join'))
    failures.push('missing worker-base input join fixture');
}

function hostRegistrations(files, failures, included) {
  const inputs = new Set();
  for (const [file, text] of files) {
    if (file.startsWith('test/') && !hostFile.test(file)) continue;
    if (!/(?:CMakeLists\.txt|\.cmake)$/.test(file)) continue;
    const code = text.replace(/#.*/g, '');
    for (const [, input] of code.matchAll(/\b((?:src|test)\/[a-z0-9-]+-(?:exe|dll)\/[\w./-]+\.(?:c(?:\.in)?|rc|def))\b/g))
      inputs.add(input);
    for (const [, unit, flags] of code.matchAll(/(src\/[\w-]+-(?:exe|dll)\/[\w./-]+\.c)"\s+"([^"]*)"/g)) {
      for (const [, name] of flags.matchAll(/\/D(\w+)=fixture_\w+/g))
        if (!new RegExp('\\b' + name + '\\s*\\(').test(files.get(unit) ?? ''))
          failures.push('missing fixture call ' + unit + ' ' + name);
    }
    if (!hostFile.test(file) || !file.endsWith('CMakeLists.txt')) continue;
    for (const [, target, source] of code.matchAll(/add_executable\((\S+)\s+(\w+\.c)\b/g)) {
      inputs.add(path.join(path.dirname(file), source));
      if (!code.includes(' COMMAND ' + target + ')')) failures.push('missing host test ' + target);
    }
  }
  const absent = new Set(hosts);
  for (const file of files.keys()) {
    if (!hostFile.test(file)) continue;
    if (file.startsWith('src/')) {
      if (file.endsWith('.c') || file.endsWith('/target.cmake')) absent.delete(file.split('/')[1]);
      if (file.endsWith('.inc') && !included.has(file)) failures.push('missing host inclusion ' + file);
    }
    if (/\.(?:c(?:\.in)?|rc|def)$/.test(file) && !inputs.delete(file))
      failures.push('missing host registration ' + file);
  }
  for (const owner of absent) failures.push('missing host owner ' + owner);
  for (const file of inputs) failures.push('missing host source ' + file);
  const worker = files.get('tools/build/worker/CMakeLists.txt') ?? '';
  for (const image of ['ntvdmd', 'vjoy']) {
    const target = 'src/' + image + '-dll/target.cmake';
    if (!worker.includes('/' + target + '"') || !files.get(target)?.includes('worker_link("' + image.toUpperCase() + '.DLL"'))
      failures.push('missing image assembly ' + target);
  }
}

// Check all references, including strings, decorated imports and generated inputs.
// Each frozen or diagnostic use consumes one allowance in exactly one file.
function legacyNames(files, failures, candidates) {
  const def = 'tools/build/worker/private-exports.def';
  const rows = (files.get(def) ?? '').split(/\r?\n/);
  for (const row of [
    '_common_base_srv_client_fail_wow_task_close@8 @16 NONAME',
    '_compat_runtime_exit_thread@4 @261 NONAME',
    '_compat_runtime_current_teb@0 @262 NONAME',
    '_common_base_srv_client_find_wow_task@12 @276 NONAME',
    'compat_runtime_create_thread_named @324 NONAME',
  ]) if (rows.filter(line => line === row).length !== 1) failures.push('missing private binding ' + def + ' ' + row);
  const start = 'OPENNT_VOID_CDECL_PARAMETER_THREAD_START_ROUTINE';
  const spawn = 'opennt_create_void_cdecl_parameter_thread';
  const noop = 'OPENNT_WOW_STARTUP_NOOP_EXIT';
  const allowed = {
    'src/compat/include/thread_start_compat.h': [start, start, spawn],
    'src/compat/xp-abi/vdmapi.h': [noop],
    'src/compat/base/launch_worker.c': [noop],
    'tools/audit/compat-bindings.csv': [start, spawn, noop],
    'test/integration/thread_start_session_fixture.c': [spawn, spawn],
    'test/support/guest-archive.mjs': ['openNtCommandHash', 'openNtCommandHash'],
    'test/integration/tools/build/verify-product-build.mjs': ['OPENNT_ADAPTER_NT_ALERT_THREAD'],
    'test/integration/tools/audit/verify-base-rpc-client-split.mjs':
      ['OpenNtBaseClient', 'OpenNtBase', 'OpenNtBaseReadGetStyle', 'OPENNT_BASE_RPC_FRONTEND_ONLY'],
  };
  for (let [file, text] of candidates) {
    if (excluded.test(file) || file.startsWith(vendor) || /^tools\/(?:historical|opennt)\//.test(file)) continue;
    if (/opennt/i.test(file)) failures.push('legacy path ' + file);
    if (!/opennt/i.test(text) || file.endsWith('.md') ||
        /^(?:tools|test\/tools)\/audit\/verify-component-symmetry\.mjs$/.test(file)) continue;
    if (cSource.test(file) || /\.(?:idl|c\.in)$/.test(file))
      text = text.replace(/"(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*'|\/\*[\s\S]*?\*\/|\/\/[^\n]*/g,
        token => token.startsWith('/') ? ' ' : token);
    if (file.endsWith('.asm')) text = text.replace(/^\s*;.*$/gm, '');
    if (file.endsWith('/sources')) text = text.replace(/^\s*#.*$/gm, '');
    for (const item of allowed[file] ?? []) {
      text = text.replace(new RegExp('(?<!\\w)' + item + '(?!\\w)'), '');
    }
    if (/opennt/i.test(text)) failures.push('legacy name ' + file + ' ' + text.match(/\w*opennt\w*/i)[0]);
  }
}

// Reuse only facts derived from a single path and its exact source text.
// Includes and peer declarations must bind against each snapshot afresh.
function parseSource(file, source) {
  const code = source.replace(/\\\r?\n/g, '').replace(/"(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*'|\/\*[\s\S]*?\*\/|\/\/[^\n]*/g,
    token => token.startsWith('/') ? ' ' : token);
  const issues = [], contracts = new Set(), peers = [];
  if (mirrorTest.test(file) || owned.test(file))
    symbols(file, code, issue => issues.push(issue), contracts, peers);
  return {references: references(file, code), issues, contracts, peers};
}

export function verifyComponentSymmetry(files = componentSources(), parsed = new Map()) {
  const contracts = new Set(), peers = [];
  const candidates = new Map(), mirrorInputs = new Map();
  const failures = [], paths = new Map(), pairs = new Set(), generated = new Set(), included = new Set();
  for (const [file, source] of files) {
    let facts = parsed.get(file);
    if (facts?.source !== source) {
      facts = {source, legacy: /opennt/i.test(file) || /opennt/i.test(source)};
      parsed.set(file, facts);
    }
    if (facts.legacy) candidates.set(file, source);
    if (mirrorTest.test(file) || /(?:CMakeLists\.txt|\.cmake)$/.test(file)) mirrorInputs.set(file, source);
    if ((file.startsWith('tools/build/') || file.startsWith('test/')) && /(?:\.cmake|CMakeLists\.txt)$/.test(file)) {
      for (const [, output] of source.matchAll(/file\(CONFIGURE OUTPUT "[^"]*\/([\w.-]+)"/g)) generated.add(output);
      for (const [, output] of source.matchAll(/ntvdm_source_projection\("?([\w./-]+)/g)) generated.add(path.basename(output));
    }
  }
  for (const file of files.keys()) {
    const key = file.toLowerCase();
    if ((owned.test(key) || mirrorTest.test(key)) && paths.has(key)) failures.push('case collision ' + file);
    paths.set(key, file);
  }
  for (const [file, source] of files) {
    if (excluded.test(file) || file.startsWith(vendor)) continue;
    const report = issue => failures.push(file + ': ' + issue);
    if (hostFile.test(file.toLowerCase())) {
      const [tree, owner, ...parts] = file.split('/');
      const name = parts.pop();
      if (!hostFile.test(file) || !hosts.has(owner) ||
          parts.length && (parts.length > 1 || !hostModules[owner]?.includes(parts[0]))) report('wrong host owner');
      if (tree === 'src' && /(?:^|_)test(?:_|\.)/.test(name)) report('misplaced test');
      if (!['README.md', 'CMakeLists.txt'].includes(name) && file !== 'src/vdmredir-dll/sources' &&
          !(tree === 'test' && /^[a-z][a-z0-9]*(?:_[a-z0-9]+)*\.asm$/.test(name)) &&
          !/^[a-z][a-z0-9]*(?:_[a-z0-9]+)*\.(?:c(?:\.in)?|h|inc|rc|def|csv|cmake)$/.test(name))
        report('wrong host filename');
    } else if (owned.test(file.toLowerCase())) {
      const [tree, layer, module, leaf, ...extra] = file.split('/');
      const role = roles.has(layer) ? module : leaf;
      if (!owned.test(file)) report('owner casing');
      if (['README.md', 'CMakeLists.txt'].includes(module) && !leaf || file === 'test/lib-win32/verify_matrix.mjs' ||
          file === 'src/lib-win32/process-hook/LICENSE.win16style') continue;
      if (roles.has(layer)) {
        if (leaf) { report('wrong role owner'); continue; }
        if (tree === 'test') {
          if (!roles.get(layer).some(name => role === name + '_test.c') &&
              file !== 'test/worker-base/input_watch_join_test.c') report('unregistered role test');
        } else if (!roles.get(layer).some(name => role === name + '.c' || role === roleHeader(layer, name)))
          report('unclassified role source');
      } else if (fixed.has(file)) {
        if (module === 'xp-abi') pairs.add('src/compat/xp-abi');
      } else if (!owners.get(layer)?.has(module) || !role || extra.length || tree === 'src' && layer === 'compat' && module === 'xp-abi') { report('wrong owner'); continue; }
      if (['README.md', 'CMakeLists.txt'].includes(role)) continue;
      if (tree === 'src' && layer === 'common' && role.endsWith('.h') && !role.endsWith('_interface.h') &&
          !role.endsWith('_internal.h')) report('unclassified common header');
      if (layer === 'common' && tree === 'src' && module === 'protocol' &&
          /^(?:(?:service|rpc_management)\.(?:idl|acf)|version\.rc)$/.test(role)) continue;
      if (!fixed.has(file) && (!stem.test(path.parse(role).name) || !/\.(?:h|c|def|mjs|cmake)$/.test(role))) report('wrong filename');
      if (role.endsWith('.c')) pairs.add(tree + '/' + layer + '/' + module);
      if (tree === 'src' && /(?:^|_)test(?:_|\.)/.test(role)) report('misplaced test');
    }
    const fixture = mirrorTest.test(file);
    if (mirrorTest.test(file.toLowerCase())) {
      if (!testOwners.has(path.dirname(file))) report('wrong mirror test owner');
      if (path.basename(file) !== 'CMakeLists.txt' &&
          !/^[a-z][a-z0-9]*(?:_[a-z0-9]+)*\.(?:c(?:\.in)?|h|mjs)$/.test(path.basename(file)))
        report('wrong mirror test filename');
    }
    if (file.startsWith('tools/')) continue;
    if (!cSource.test(file) && !((fixture || hostFile.test(file)) && file.endsWith('.c.in'))) continue;
    const facts = parsed.get(file);
    const item = facts.parsed ??= parseSource(file, source);
    imports(file, item.references, paths, report, generated, included);
    for (const issue of item.issues) report(issue);
    for (const name of item.contracts) contracts.add(name);
    peers.push(...item.peers);
  }
  for (const [layer, owners] of [['lib-win32', modules], ['compat', compat]]) {
    for (const module of owners) for (const tree of ['src', 'test']) {
      const owner = tree + '/' + layer + '/' + module;
      if (!pairs.has(owner)) failures.push('missing owner ' + owner);
    }
  }
  // Different module implementations and test doubles must bind to an
  // actual production declaration with its canonical module prefix.
  for (const {file, name} of peers)
    if (!contracts.has(name)) failures.push(file + ': wrong symbol ' + name + ', missing provider');
  legacyNames(files, failures, candidates);
  commonRegistrations(files, failures);
  roleRegistrations(files, failures, contracts);
  hostRegistrations(files, failures, included);
  registrations(files, failures);
  compatRegistrations(files, failures);
  // Only the CMake graph and mirror fixtures affect this registration check.
  // Preserve iteration order because graph fragments are joined in that order.
  const inputs = [...mirrorInputs];
  const last = parsed.get(mirrorRegistrations);
  if (last?.inputs.length !== inputs.length || inputs.some(([file, source], i) =>
      last.inputs[i][0] !== file || last.inputs[i][1] !== source)) {
    const issues = [];
    mirrorRegistrations(mirrorInputs, issues);
    parsed.set(mirrorRegistrations, {inputs, issues});
  }
  failures.push(...parsed.get(mirrorRegistrations).issues);
  for (const file of [...Object.keys(bindings), ...Object.keys(edges), ...fixed.keys(), ...reserved.keys()]) if (!files.has(file)) failures.push('stale exception file ' + file);
  return failures;
}

if (process.argv[1] === fileURLToPath(import.meta.url)) {
  const issues = verifyComponentSymmetry();
  if (issues.length) {
    console.error(issues.join('\n'));
    process.exitCode = 1;
  } else console.log('Component symmetry passed for lib-win32, compat, mirror tests, common, both E roles and eleven host images.');
}
