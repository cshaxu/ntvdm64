import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { repo } from '../fixture-process.mjs';

// Accept the literal subset emitted by our single-configuration CMake graph.
// Do not include or evaluate a build-tree script. Even CTest --show-only
// writes LastTest.log, and re-running CMake at discovery would rebuild inputs.
function argumentsOf(body) {
    const tokens = /(?:"([^"\\$\r\n]*)"|\[\[([^\r\n]*?)\]\]|([A-Z_]+))(?: +|$)/y;
    const args = [];
    while (tokens.lastIndex < body.length) {
        const match = tokens.exec(body);
        assert(match, 'Unsupported CTest arguments: ' + body);
        args.push(match[1] ?? match[2] ?? match[3]);
    }
    return args;
}

function inside(root, value) {
    const file = path.resolve(value);
    assert(path.isAbsolute(value) && (file === root || file.startsWith(root + path.sep)),
        'Unexpected CTest path: ' + value);
    return file;
}

function readProperties(pairs) {
    assert(pairs.length % 2 === 0, 'Unpaired CTest property');
    const result = new Map();
    for (let i = 0; i < pairs.length; i += 2) {
        const key = pairs[i];
        assert(!result.has(key), 'Duplicate CTest property: ' + key);
        let value = pairs[i + 1];
        switch (key) {
        case 'LABELS': case 'ENVIRONMENT': value = value.split(';'); break;
        case 'RUN_SERIAL':
            assert(/^(?:1|0|ON|OFF|TRUE|FALSE)$/i.test(value));
            value = /^(?:1|ON|TRUE)$/i.test(value);
            break;
        case 'TIMEOUT': case 'COST': case 'PROCESSORS':
            value = Number(value);
            assert(Number.isSafeInteger(value) && value > 0, 'Invalid CTest ' + key);
            break;
        default: break; // ctestPlan rejects all unimplemented properties before dispatch.
        }
        result.set(key, value);
    }
    return result;
}

function requireInput(file) {
    try {
        assert.equal(fs.realpathSync.native(file).toLowerCase(), file.toLowerCase(), 'Linked CTest input: ' + file);
    } catch (error) {
        if (error.code !== 'ENOENT') throw error;
        throw new Error('Missing CTest input: ' + file + '. Build test inputs before running L0.', {cause: error});
    }
}

function registration(cache, tree, dir, command, fields) {
    const [name, ...args] = command;
    const [id, marker, ...pairs] = fields;
    assert(name === id && marker === 'PROPERTIES' && args.length, 'Unpaired CTest registration: ' + name);
    const props = readProperties(pairs);
    if (props.get('LABELS')?.includes('integration')) return;
    const trace = props.get('_BACKTRACE_TRIPLES').split(';');
    // Both upstream corpora register through the Lib helper.
    const source = /[\\/]test[\\/]lib[\\/]support[\\/]register\.cmake$/.test(trace[0]) ? trace[3] : trace[0];
    props.delete('_BACKTRACE_TRIPLES');
    const relocate = value => path.join(tree, path.relative(cache, inside(cache, value))).replaceAll('\\', '/');
    const cwd = props.get('WORKING_DIRECTORY');
    if (cwd) {
        if (props.has('SHARED_TEST_TARGET')) props.delete('WORKING_DIRECTORY');
        else props.set('WORKING_DIRECTORY', relocate(cwd));
    }
    const target = props.get('SHARED_TEST_TARGET');
    if (/^lib-test-storage-(storage-(file|medium|read|utf8)|(linux|win32)-file)$/.test(target)) {
        assert(args.length === 1 && path.resolve(args[0]) === path.join(dir, target + '.exe'),
            'Unexpected storage test registration: ' + name);
        args[0] = path.join(cache, 'unit-' + target + '.exe');
    }
    let module;
    if (props.has('NTVDM_UNIT_MODULE')) {
        assert.equal(props.get('NTVDM_UNIT_MODULE'), 'ON');
        props.delete('NTVDM_UNIT_MODULE');
        const image = path.basename(inside(cache, args[0]));
        assert(/^[a-z0-9_-]+\.exe$/i.test(image), 'Unexpected case module: ' + image);
        module = 'ctest-' + image.slice(0, -4) + '.dll';
        requireInput(path.join(cache, module));
    }
    const folders = [];
    const mapped = args.map(arg => {
        const workspace = /^(-D(?:TEST_WORK_DIR|KVM_NAMING_ROOT)=)(.+)$/.exec(arg);
        if (workspace) {
            if (workspace[1] === '-DKVM_NAMING_ROOT=' && path.resolve(workspace[2]) === repo) return arg;
            const folder = relocate(workspace[2]);
            folders.push(folder);
            return workspace[1] + folder;
        }
        const mock = /^<TEST_MOCK_ROOT:([\w-]+)>$/.exec(arg);
        if (mock) return path.join(relocate(dir), mock[1]);
        const fixture = /^<TEST_WORK_DIR:([\w-]+)>$/.exec(arg);
        if (fixture) {
            const folder = path.join(relocate(dir), fixture[1]);
            folders.push(folder);
            return folder;
        }
        if (arg === '<TEST_HOST_FILE>') {
            // Existing, verified host input outside the mapped root.
            assert((folders.length === 1 || args[1].startsWith('<TEST_MOCK_ROOT:')) && args.indexOf(arg) === args.lastIndexOf(arg), 'Unexpected host witness');
            return path.join(dir, 'CTestTestfile.cmake');
        }
        return arg;
    });
    if (folders.length && !cwd) props.set('WORKING_DIRECTORY', relocate(dir));
    const properties = Array.from(props, ([name, value]) => ({name, value}));
    return {name, source, command: mapped, properties, folders, module};
}

export function readCTest(cache, tree) {
    const tests = [];
    const visited = new Set();
    function visit(dir) {
        const file = path.join(dir, 'CTestTestfile.cmake');
        assert(!visited.has(file), 'Duplicate CTest registration directory');
        visited.add(file);
        requireInput(file);
        let pending;
        for (const line of fs.readFileSync(file, 'utf8').split(/\r?\n/)) {
            if (!line || line.startsWith('#')) continue;
            const match = /^(subdirs|add_test|set_tests_properties)\((.*)\)$/.exec(line);
            assert(match, 'Unsupported CTest statement: ' + line);
            const args = argumentsOf(match[2]);
            if (pending) {
                assert.equal(match[1], 'set_tests_properties', 'Incomplete CTest registration');
                const test = registration(cache, tree, dir, pending, args);
                if (test) tests.push(test);
                pending = undefined;
            } else if (match[1] === 'subdirs') {
                assert(args.length === 1 && args[0].split('/').every(part => /^[\w-][\w.-]*$/.test(part)),
                    'Invalid CTest subdirectory');
                visit(path.join(dir, args[0]));
            } else {
                assert.equal(match[1], 'add_test');
                pending = args;
            }
        }
        assert(!pending, 'Incomplete CTest registration: ' + file);
    }
    visit(cache);
    if (tests.some(test => test.module)) requireInput(path.join(cache, 'ctest-batch.exe'));
    return { tests };
}

export function verifyCTestCommand([file, ...args], cache, cmake) {
    const exe = path.resolve(file);
    if (exe.toLowerCase() === path.resolve(cmake).toLowerCase()) {
        assert.equal(args.at(-2), '-P');
        assert(args.slice(0, -2).every(value => value.startsWith('-D')));
        const script = inside(repo, args.at(-1));
        assert(['src', 'test'].some(root =>
            script.startsWith(path.join(repo, root) + path.sep)) && script.endsWith('.cmake'),
            'Unexpected CTest script: ' + script);
        requireInput(script);
        for (const arg of args) if (arg.startsWith('-DPROGRAM=')) verifyCTestCommand([arg.slice(10)], cache, cmake);
    } else {
        assert(inside(cache, file).endsWith('.exe'));
        requireInput(exe);
        for (const arg of args) {
            if (path.isAbsolute(arg) && path.resolve(arg).startsWith(cache + path.sep)) requireInput(path.resolve(arg));
        }
    }
}
