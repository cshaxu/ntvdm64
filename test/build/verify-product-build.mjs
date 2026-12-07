import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';
import { buildFixture, fixtureOptions, freshEvidence, hashFile, repo, runOwned } from '../observation/fixture-process.mjs';

const [mode, ...args] = process.argv.slice(2);
const checks = new Map([['softpc-profile', softpcProfile], ['worker-diagnostics', workerDiagnostics], ['endian', endian]]);
assert(checks.has(mode), 'Expected softpc-profile, worker-diagnostics or endian');

function softpcProfile() {
    const { CandidateRoot, Component } = fixtureOptions([], ['CandidateRoot', 'Component'], args);
    const native = [
        ['worker', 'ntvwm.exe', 'worker-native'], ['frontend', 'ntcon.exe'], ['monitor', 'ntmon.exe'],
        ['launcher', 'run16.exe'], ['service', 'ntsrv.exe'], ['hook', 'nthook64.dll', 'hook64']
    ];
    const targets = [
        ['x86', 'worker', 'ntvdm.exe', 'worker-x86'], ['x86', 'wow32', 'wow32.dll'],
        ...native.map(row => ['x64', ...row])
    ];
    assert(!Component || targets.some(([, component]) => Component === component), 'Unknown product component');
    const profile = ['CCPU', 'CPU_40_STYLE', 'NEW_CPU', 'C_VID', 'SPC386', 'SIM32', 'V7VGA', 'PROD', 'NTVDM', 'ANSI'];
    const sourceFlags = new Set([...profile, 'CPU_PRIVATE']);
    const scanned = new Set(), problems = [];
    let checked = 0, generatedWowTables = 0;
    for (const [arch, component, target, candidate = component] of targets) {
        if (Component && component !== Component) continue;
        const architecture = 'msvc-' + arch + '-release';
        const build = path.resolve(CandidateRoot ? path.join(CandidateRoot, candidate) :
            path.join(repo, 'build/.ninja', architecture, component));
        const cache = fs.readFileSync(path.join(build, 'CMakeCache.txt'), 'utf8');
        const ninja = /^CMAKE_MAKE_PROGRAM:[^=]+=(.+)$/m.exec(cache)?.[1].trim();
        assert(ninja, 'Missing Ninja executable in ' + build);
        const commands = execFileSync(ninja, ['-t', 'commands', target], {
            cwd: build, encoding: 'utf8', timeout: 30000, windowsHide: true, maxBuffer: 64 * 1024 * 1024
        });
        const query = file => execFileSync(ninja, ['-t', 'query', file],
            { cwd: build, encoding: 'utf8', timeout: 10000, windowsHide: true });
        for (const command of commands.split(/\r?\n/)) {
            if (!/\bcl\.exe"?\s+(?:[/\-]\w|@)/i.test(command)) continue;
            const match = /("[^"]+\.(?:c|cpp|cxx)"|\S+\.(?:c|cpp|cxx))\s*$/i.exec(command);
            assert(match, 'Unrecognized compile command: ' + command);
            const source = path.resolve(build, match[1].replace(/^"|"$/g, ''));
            const relative = path.relative(repo, source).replaceAll('\\', '/').toLowerCase();
            if (/^src\/(?:mvdm-host|non-mvdm)\//.test(relative)) continue;
            if (component === 'worker' && arch === 'x86' &&
                source.toLowerCase() === path.join(build, 'generated/base_vdm_config.c').toLowerCase()) continue;
            if (component === 'wow32' && source.toLowerCase() === path.join(build, 'wowit.c').toLowerCase()) {
                // The original thunk generator owns this source and its original compiler profile.
                const owner = query('wowit.c');
                assert.match(owner, /input: CUSTOM_COMMAND[\s\S]*\bgenwowit\.exe\b/);
                assert.match(owner.replaceAll('\\', '/'), /\/src\/mvdm-host\/wow32\/wow\.it\b/i);
                assert.match(owner, /outputs:[\s\S]*\bcmake_object_order_depends_target_original_wowit\b/);
                ++generatedWowTables;
                continue;
            }
            if (component === 'wow32' && relative === 'test/build/wow_thunk_macro_boundary.c' &&
                command.includes('/DWOW_ORIGINAL_THUNK_BUILD')) continue;

            ++checked;
            const definitions = new Set([...command.matchAll(/(?:^|\s)[/-]D([A-Za-z_][A-Za-z_0-9]*)/g)].map(match => match[1]));
            const leaked = [...profile].sort().concat('WIN32', 'OPENNT_ADAPTER_NT_ALERT_THREAD').filter(name => definitions.has(name));
            if (leaked.length) problems.push(architecture + '/' + component + ': ' + source + ': ' + leaked.join(', '));
            if (!relative.startsWith('src/') || scanned.has(relative)) continue;
            scanned.add(relative);
            fs.readFileSync(source, 'utf8').split(/\r?\n/).forEach((line, index) => {
                if (!/^\s*#\s*(?:if|ifdef|ifndef|elif|define)\b/.test(line)) return;
                const used = [...new Set(line.match(/\b[A-Za-z_][A-Za-z_0-9]*\b/g))].filter(name => sourceFlags.has(name)).sort();
                if (used.length) problems.push(source + ':' + (index + 1) + ': ' + used.join(', '));
            });
        }
    }
    assert(checked, 'No authored compile commands inspected');
    assert(!problems.length, 'SoftPC profile leaked into authored code:\n' + problems.join('\n'));
    console.log('PASS ' + checked + ' authored/generated product commands without SoftPC profile flags' +
        ' (' + generatedWowTables + ' generated original WOW table)');
}

function workerDiagnostics() {
    const { Root } = fixtureOptions(['Root'], [], args);
    const variants = [
        ['environment', ['command_environment_trace']], ['wow-environment', ['wow_initial_environment_trace']],
        ['command-dispatch', ['command_dispatch_trace']], ['thread-exit', ['wow_thread_exit_trace']],
        ['exception', ['dpmi_exception_trace']], ['dpmi', ['dpmi_dispatch_trace']],
        ['dpmi-lifecycle', ['dpmi_dispatch_trace']], ['dpmi-pointer', ['dpmi_pointer_trace']],
        ['dpmi-ioctl', ['dpmi_ioctl_boundary']], ['dpmi-xmem-failure', ['dpmi_xmem_failure', 'dpmi_dispatch_trace']],
        ['command-client', ['ntvdm_command_client_diagnostic'], ['frontend_rpc_client', 'base_dispatch']]
    ];
    const startup = [
        ['win101-guard', 'win101_guard_entry'], ['win31-guard', 'win101_guard_entry'],
        ['win101-palette', 'win101_palette_trace_entry'], ['win31-console', 'win31_console_trace_entry']
    ];
    function inspect(variant) {
        const file = path.join(Root, variant, 'ntvdm.exe');
        assert.equal(fs.readFileSync(file).toString('ascii', 0, 2), 'MZ', variant);
        return { sha256: hashFile(file).toLowerCase(), map: fs.readFileSync(file + '.map', 'utf8') };
    }
    const results = variants.map(([variant, owners, retained = []]) => {
        const { sha256, map } = inspect(variant);
        for (const name of [...owners, ...retained]) assert(map.includes(':' + name + '.obj'), variant + ':' + name);
        return { variant, owners, sha256 };
    });
    for (const [variant, entry] of startup) {
        const { sha256, map } = inspect(variant);
        for (const owner of ['_' + entry, 'observer.obj', 'startup_hooks.obj']) assert(map.includes(owner), variant + ':' + owner);
        results.push({ variant, entry, sha256 });
    }
    console.log(JSON.stringify({ linked_variants: results.length, runtime_tested: false, results }, null, 2));
}

async function endian() {
    const { Scratch, Architecture = 'x86' } = fixtureOptions(['Scratch'], ['Architecture'], args);
    assert(['x86', 'x64'].includes(Architecture), 'Expected x86 or x64');
    const scratch = freshEvidence('Scratch', ['--scratch', Scratch]);
    const cache = path.join(repo, 'build/.ninja/fixtures-' + Architecture);
    for (const [target, rejects] of [['host-cpu-endian', false], ['host-cpu-endian-default', false], ['host-cpu-endian-reject', true]]) {
        const stdout = path.join(scratch, target + '.log'), stderr = path.join(scratch, target + '.err');
        const build = await buildFixture([Architecture, target], { stdout, stderr });
        if (rejects) {
            assert.notEqual(build.exit, 0, 'Excluded CPU30 unexpectedly compiled');
            assert.match(fs.readFileSync(stdout, 'utf8') + fs.readFileSync(stderr, 'utf8'),
                /Excluded original conditional branch/);
        } else {
            assert.equal(build.exit, 0, 'Byte-order fixture compile failed: ' + stdout);
            const run = await runOwned(path.join(cache, target + '.exe'), [], {
                cwd: scratch, stdout: path.join(scratch, target + '.run.log'), timeout: 30000
            });
            assert.equal(run.exit, 0, 'Actual register low/high byte layout is incorrect: ' + target);
        }
    }
    console.log('PASS fixed register byte layout with/without legacy macro and CPU30 rejection');
}

await checks.get(mode)();
