import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath, pathToFileURL } from 'node:url';

const repo = fileURLToPath(new URL('../../', import.meta.url));
const graphs = {
    'x86/worker': ['ntvdm.exe', 'VCDEX.DLL', 'VDMREDIR.dll', 'nthook32.dll'],
    'x86/wow32': ['wow32.dll'],
    'x64/win32': ['all'],
    'x64/frontend': ['ntcon.exe'],
    'x64/service': ['ntsrv.exe'],
    'x64/launcher': ['run16.exe'],
    'x64/monitor': ['ntmon.exe'],
    'x64/worker': ['ntvwm.exe'],
    'x64/hook': ['nthook64.dll']
};

function canonical(file) {
    const absolute = path.resolve(file);
    const resolved = fs.existsSync(absolute) ? fs.realpathSync.native(absolute) : absolute;
    return process.platform === 'win32' ? resolved.toLowerCase() : resolved;
}

function inside(file, root) {
    return file === root || file.startsWith(root + path.sep);
}

function readNinja(directory, tool, targets) {
    return execFileSync('ninja', ['-C', directory, '-t', tool, ...targets],
        { encoding: 'utf8', windowsHide: true, maxBuffer: 64 * 1024 * 1024 });
}

export function verifyBoundary(graph, products, ninja = readNinja) {
    const [arch, component] = graph.split('/');
    const directory = path.join(repo, 'build/.ninja', 'msvc-' + arch + '-release', component);
    const root = canonical(repo);
    const src = canonical(path.join(repo, 'src'));
    const aliases = path.join(canonical(directory), 'shared/lib/include/win32');
    const checked = new Set();
    function permits(file, roots) {
        if (!inside(file, root)) return true;
        if (!inside(file, aliases)) return roots.some(owner => inside(file, owner));
        const match = /^lib\/types\/os_([a-z0-9_]+_interface\.h)$/.exec(path.relative(aliases, file).replaceAll('\\', '/'));
        if (!match || !roots.includes(aliases)) return false;
        if (!checked.has(file)) {
            const pinned = path.join(src, 'lib/types/win32', match[1]);
            assert(fs.readFileSync(file).equals(fs.readFileSync(pinned)), 'Modified platform alias: ' + file);
            checked.add(file);
        }
        return true;
    }
    const unitRoots = new Map();
    const rootsFor = owner => {
        const names = owner === 'compat' ? [owner, 'lib', 'lib-win32'] : owner === 'kvm' ? [owner, 'lib'] : [owner];
        const roots = names.map(name => canonical(path.join(src, name)));
        if (owner === 'lib' || owner === 'kvm') roots.push(aliases);
        return roots;
    };
    const adapterIncludes = ['include', 'xp-abi', 'wow'].map(name => canonical(path.join(src, 'compat', name)));
    const read = (tool, targets) => ninja(directory, tool, targets).replaceAll('\\', '/').split(/\r?\n/);
    // Compiler dependency lists repeat the same SDK headers for each object.
    // Re-evaluate permissions for every owner, cache paths only within this graph.
    const resolved = new Map();
    function resolve(value) {
        if (!resolved.has(value))
            resolved.set(value, canonical(path.resolve(directory, value.trim().replace(/^"|"$/g, ''))));
        return resolved.get(value);
    }

    const commands = read('commands', products);
    const shared = arch === 'x64' && component !== 'win32';
    if (shared) assert(commands.some(line => line.includes('-P lib-win32-inputs.cmake')),
        graph + ': missing shared provider graph');
    for (const command of commands) {
        // Check direct fixture inputs before filtering for library-owned objects.
        assert(!/\/test\/(?:lib|kvm|support|integration\/observation|lib-win32)\/[^"]+\.c"?$/i.test(command),
            graph + ': test-only source in product build: ' + command);
        const source = command.match(/\s+"?[^" ]*\/src\/(lib|kvm|lib-win32|compat)\/[^" ]+\.c"?$/i);
        if (!source) continue;
        assert(!shared || source[1].toLowerCase() !== 'lib-win32',
            graph + ': duplicate x64 provider ' + source[0]);
        const output = command.match(/(?:^|\s)[/-]Fo(?:"([^"]+)"|(\S+))/i);
        assert(output, graph + ': compiler output missing: ' + command);
        const object = output[1] || output[2];
        const roots = rootsFor(source[1].toLowerCase());
        for (const include of command.matchAll(/(?:^| )[/-]I\s*(?:"([^"]+)"|(\S+))/gi)) {
            const includePath = resolve(include[1] || include[2]);
            assert(includePath === src || roots.includes(includePath) ||
                (source[1].toLowerCase() === 'compat' && adapterIncludes.includes(includePath)),
            graph + '/' + object + ': unexpected include root ' + include[0]);
        }
        assert(!/(?:^| )[/-]FI/i.test(command), graph + '/' + object + ': forced header');
        unitRoots.set(object, roots);
    }

    if (!unitRoots.size && shared && ['monitor', 'hook'].includes(component)) return 0;
    assert(unitRoots.size, graph + ': no A/B objects found');
    const valid = new Set();
    let current;
    for (const row of read('deps', [...unitRoots.keys()])) {
        if (!row.startsWith(' ')) {
            current = row.split(': #deps', 1)[0];
            if (unitRoots.has(current) && row.includes('(VALID)')) valid.add(current);
        } else if (unitRoots.has(current)) {
            const header = resolve(row);
            assert(permits(header, unitRoots.get(current)),
                graph + '/' + current + ': reads ' + header);
        }
    }
    assert.equal(valid.size, unitRoots.size, graph + ': missing current compiler evidence for ' +
        [...unitRoots.keys()].filter(unit => !valid.has(unit)).join(', '));

    const groups = new Map();
    for (const [unit, roots] of unitRoots) {
        const key = roots.join('|');
        if (!groups.has(key)) groups.set(key, { roots, objects: [] });
        groups.get(key).objects.push(unit);
    }
    for (const { roots, objects } of groups.values()) {
        for (const row of read('inputs', objects)) {
            // Ninja reports the CMake object-order phony node as its working directory.
            if (!row.trim() || row.trim() === '.') continue;
            const prerequisite = resolve(row);
            assert(permits(prerequisite, roots),
                graph + ': unexpected build prerequisite ' + prerequisite);
        }
    }
    return unitRoots.size;
}

// A link prerequisite alone does not prove the image pulled code from the archive.
export function verifyFrontendProviders(map) {
    for (const [archive, prefix] of [['kvm-window', 'kvm_window_'], ['kvm-base', 'kvm_base_hotkey_']]) {
        const symbol = new RegExp('\\s' + prefix + '\\w+\\s+[a-f0-9]+\\s+f\\s+' + archive + ':[^\\s]+\\.obj', 'i');
        assert(symbol.test(map), 'NTCON lacks a live ' + archive + ' provider');
    }
}

if (process.argv[1] && import.meta.url === pathToFileURL(process.argv[1]).href) {
    for (const [graph, products] of Object.entries(graphs)) {
        const count = verifyBoundary(graph, products);
        console.log(graph + ': ' + count + ' A/B objects checked');
    }
    verifyFrontendProviders(fs.readFileSync(path.join(repo, 'build/.ninja/msvc-x64-release/frontend/ntcon.exe.map'), 'utf8'));
}
