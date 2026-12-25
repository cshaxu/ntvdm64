// Source ownership complements the configured compiler and registration checks.
import { readdirSync, readFileSync } from 'node:fs';
import { posix as path } from 'node:path';
import { fileURLToPath } from 'node:url';

const modules = new Set('crt-compat file handle pipe process-hook process-image process-launch process-observation rpc thread'.split(' '));
const vendor = 'src/lib-win32/process-hook/minhook/';
const excluded = /^(?:(?:src|test)\/(?:lib|kvm)|src\/(?:mvdm-(?:guest|host|templates)|non-mvdm))\//;
const owned = /^(src|test)\/lib-win32\//;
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
  'test/integration/observation/win31_console_api_trace.c': [vendor + 'src/buffer.h'],
  'test/support/process-hook/late_patch.c': [vendor + 'src/buffer.h', vendor + 'src/trampoline.h'],
  'test/lib-win32/process-hook/late_guard_race.c': ['test/support/process-hook/late_guard.h'],
  'test/lib-win32/process-hook/link.c': ['test/support/process-hook/late_patch.h'],
};
const mocks = {
  'pipe/observed_interface.h': 'ReadFile WriteFile GetOverlappedResult',
  'pipe/pipe_transfer_test.c': 'GetLastError WaitForSingleObject ResetEvent ReadFile WriteFile WaitForMultipleObjects CancelIoEx GetOverlappedResult',
  'process-hook/helper_fixture.c': 'GetModuleFileNameW GetSystemDirectoryW GetSystemWow64DirectoryW GetCommandLineW',
  'process-launch/attributes_test.c': 'InitializeProcThreadAttributeList UpdateProcThreadAttribute DeleteProcThreadAttributeList HeapAlloc HeapFree GetLastError',
  'process-observation/console_members_test.c': 'HeapAlloc HeapFree GetConsoleProcessList',
  'process-observation/observation_failure_test.c': 'GetProcessTimes GetProcessId',
  'rpc/local_binding_test.c': 'RpcStringBindingComposeW RpcBindingFromStringBindingW RpcBindingSetAuthInfoW RpcBindingFree RpcStringFreeW',
  'rpc/peer_test.c': 'RpcServerInqCallAttributesW GetProcessId WaitForSingleObject',
};
for (const [file, names] of Object.entries(mocks)) bindings['test/lib-win32/' + file] = ['SDK mock', names];

export function componentSources() {
  const root = fileURLToPath(new URL('../../', import.meta.url));
  const files = new Map();
  function visit(dir) {
    for (const entry of readdirSync(root + dir, { withFileTypes: true })) {
      const file = dir + '/' + entry.name;
      if (excluded.test(file + '/')) continue;
      if (entry.isDirectory()) visit(file);
      else if (owned.test(file.toLowerCase()) || cSource.test(file))
        files.set(file, file.startsWith(vendor) ? '' : readFileSync(root + file, 'utf8'));
    }
  }
  visit('src');
  visit('test');
  for (const file of ['tools/build/worker/units.cmake', 'tools/build/fixtures/CMakeLists.txt', 'tools/build/wow32/crt-tests.cmake'])
    files.set(file, readFileSync(root + file, 'utf8'));
  return files;
}

function declarations(code, check) {
  // Keep file-scope signatures, not calls, fields, parameters or local names.
  const body = code.replace(/^\s*#.*$/gm, '').replace(/"(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*'/g, ' ');
  let depth = 0, statement = '';
  for (const [token] of body.matchAll(/[^{};]+|[{};]/g)) {
    if (token === '}') { --depth; continue; }
    if (token === '{') {
      if (depth++) continue;
      const tag = statement.match(/\b(struct|union|enum)\s*(\w+)?\s*$/);
      if (tag?.[2]) check(tag[2]);
      if (tag || statement.includes('=')) continue;
    } else if (depth) continue;
    else if (token !== ';') { statement += token; continue; }
    const head = statement.split('=')[0].replace(/\b__declspec\s*\([^)]*\)/g, '').trim();
    const callback = head.match(/^[^(]*\(\s*(?:WINAPI|CALLBACK|NTAPI|__cdecl|__stdcall)?\s*\*\s*(\w+)\s*\)/);
    const name = callback?.[1] ?? head.match(/\b(\w+)\s*\(/)?.[1] ?? head.match(/\b(\w+)\s*(?:\[[^\]]*\]\s*)*$/)?.[1];
    if (name && !/^(?:C_ASSERT|_Static_assert)$/.test(name) && !/^(?:typedef\s+)?(?:struct|union|enum)$/.test(head)) check(name);
    statement = '';
  }
  for (const [, list] of body.matchAll(/\benum\s*\w*\s*\{([^}]*)\}/g))
    for (const [, name] of list.matchAll(/(?:^|,)\s*(\w+)/g)) check(name, true);
}

function symbols(file, code, report) {
  const [tree, , module] = file.split('/');
  const prefix = 'lib_win32_' + module.replaceAll('-', '_') + (tree === 'test' ? '_test_' : '_');
  const [reason, names] = bindings[file] ?? [];
  const unused = new Set(names?.split(' '));
  function check(name, upper = false, value = '') {
    if (!upper && tree === 'test' && file.endsWith('.c') && /^(?:main|wmain)$/.test(name)) return;
    if (unused.has(name) && (reason === 'SDK mock' ? upper && value.startsWith(prefix) : upper === /^[A-Z0-9_]+$/.test(name))) {
      unused.delete(name);
      return;
    }
    const lower = upper ? name.toLowerCase() : name;
    if (!lower.startsWith(prefix) || !stem.test(lower.slice(prefix.length)) || (upper && name !== name.toUpperCase()))
      report('wrong symbol ' + name + ', expected ' + (upper ? prefix.toUpperCase() : prefix));
  }
  for (const [, name, value] of code.matchAll(/^\s*#\s*define\s+(\w+)[ \t]*(\w*)/gm)) check(name, true, value);
  declarations(code, check);
  for (const name of unused) report('stale exception ' + name + ' (' + reason + ')');
}

function imports(file, code, paths, report) {
  const unused = new Set(edges[file]);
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
      if (owned.test(file)) report('unresolved include ' + operand);
      continue;
    }
    const roots = operand.startsWith('"') ? [path.dirname(file), 'src', 'test', ''] : ['src', 'test', ''];
    const choices = roots.map(root => path.join(root, ref));
    const target = choices.find(item => paths.has(item.toLowerCase()));
    if (!target) {
      if (choices.some(item => owned.test(item.toLowerCase())) && ref.includes('lib-win32/') ||
          owned.test(file) && (ref.includes('/') || operand.startsWith('"'))) report('unresolved include ' + ref);
      continue;
    }
    const actual = paths.get(target.toLowerCase());
    if (!owned.test(file) && !owned.test(actual)) continue;
    if (target !== actual) report('include casing ' + ref);
    const [tree, , module] = file.split('/');
    if (tree === 'src' && actual.startsWith('test/')) report('production imports test ' + actual);
    if (unused.delete(actual)) continue;
    if (!owned.test(actual)) {
      report('outward include ' + actual);
    } else if (!owned.test(file) || actual.split('/')[2] !== module || file.endsWith('_interface.h')) {
      if (!actual.endsWith('_interface.h') || actual.startsWith(vendor)) report('private include ' + actual);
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

export function verifyComponentSymmetry(files = componentSources()) {
  const failures = [], paths = new Map(), pairs = new Set();
  for (const file of files.keys()) {
    const key = file.toLowerCase();
    if (owned.test(key) && paths.has(key)) failures.push('case collision ' + file);
    paths.set(key, file);
  }
  for (const [file, source] of files) {
    if (excluded.test(file) || file.startsWith(vendor)) continue;
    const report = issue => failures.push(file + ': ' + issue);
    if (owned.test(file.toLowerCase())) {
      const [tree, , module, role, ...extra] = file.split('/');
      if (!owned.test(file)) report('owner casing');
      if (['README.md', 'CMakeLists.txt'].includes(module) && !role || file === 'test/lib-win32/verify_matrix.mjs' ||
          file === 'src/lib-win32/process-hook/LICENSE.win16style') continue;
      if (!modules.has(module) || !role || extra.length) { report('wrong owner'); continue; }
      if (['README.md', 'CMakeLists.txt'].includes(role)) continue;
      if (!stem.test(path.parse(role).name) || !/\.(?:h|c|def|mjs)$/.test(role)) report('wrong filename');
      if (role.endsWith('.c')) pairs.add(tree + '/lib-win32/' + module);
      if (tree === 'src' && /(?:^|_)test(?:_|\.)/.test(role)) report('misplaced test');
    }
    if (!cSource.test(file)) continue;
    const code = source.replace(/\\\r?\n/g, '').replace(/"(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*'|\/\*[\s\S]*?\*\/|\/\/[^\n]*/g,
      token => token.startsWith('/') ? ' ' : token);
    imports(file, code, paths, report);
    if (owned.test(file)) symbols(file, code, report);
  }
  for (const module of modules) for (const tree of ['src', 'test']) {
    const owner = tree + '/lib-win32/' + module;
    if (!pairs.has(owner)) failures.push('missing owner ' + owner);
  }
  registrations(files, failures);
  for (const file of [...Object.keys(bindings), ...Object.keys(edges)]) if (!files.has(file)) failures.push('stale exception file ' + file);
  return failures;
}

if (process.argv[1] === fileURLToPath(import.meta.url)) {
  const issues = verifyComponentSymmetry();
  if (issues.length) {
    console.error(issues.join('\n'));
    process.exitCode = 1;
  } else console.log('Component symmetry passed for lib-win32.');
}
