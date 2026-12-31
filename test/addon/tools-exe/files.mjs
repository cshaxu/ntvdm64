import assert from 'node:assert/strict';
import { createHash, randomBytes } from 'node:crypto';
import { spawn, spawnSync, execFileSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';
import { freshEvidence, hashFile } from '../../support/fixture-process.mjs';

const physical = { fs, freshEvidence, hashFile, spawnSync, execFileSync };
export const driverFor = tool => path.resolve(path.dirname(tool), '..', 'addon-cli-driver.exe');

function word(value) {
    const bytes = Buffer.alloc(4);
    bytes.writeUInt32LE(value);
    return bytes;
}

// One driver serves every utility in the batch. The
// supervisor owns the isolated desktop and job. Do not allocate a console.
export function toolSession(signal) {
    let active;
    async function close() {
        if (!active) return;
        const {child, closed, file, driverSha256} = active;
        active = null;
        const timer = setTimeout(() => child.kill(), 5000);
        try {
            child.stdin.end(word(0));
            assert.equal(await closed, 0, 'Addon unit driver failed: ' + file);
            assert.equal(hashFile(file), driverSha256, 'Addon driver changed during session');
        } finally { clearTimeout(timer); }
    }
    async function run(tool, args, input, timeout) {
        signal?.throwIfAborted();
        const file = driverFor(tool);
        if (active?.file !== file) {
            await close();
            const driverSha256 = hashFile(file);
            const child = spawn(file, ['--files'], {stdio:'pipe', signal,
                windowsHide: !process.env.NTVDM_SUITE_DESKTOP || process.env.NTVDM_UNIT_REPORT !== 'stdout'});
            const closed = new Promise(resolve => child.once('close', resolve));
            const state = {file, driverSha256, child, closed, output:child.stdout[Symbol.asyncIterator](), stderr:''};
            child.stderr.setEncoding('utf8').on('data', text => { state.stderr += text; });
            child.on('error', error => { state.stderr += error.message; });
            child.stdin.on('error', () => child.kill());
            active = state;
        }
        const {child, output, closed} = active;
        const timer = setTimeout(() => child.kill(), timeout);
        try {
            const delimiter = randomBytes(16);
            const command = Buffer.from(args.join('\0') + '\0', 'utf16le');
            child.stdin.write(Buffer.concat([word(command.length), command, delimiter, input]));
            let bytes = Buffer.alloc(0);
            do {
                const {value, done} = await output.next();
                assert(!done, file + ' stopped before receipt\n' + active.stderr);
                bytes = Buffer.concat([bytes, value]);
                assert(bytes.length <= 16 * 1024 * 1024, 'Oversized addon receipt');
            } while (!bytes.subarray(-delimiter.length).equals(delimiter));
            const stderr = active.stderr;
            active.stderr = '';
            return {stdout:bytes.subarray(0, -delimiter.length), stderr, driverSha256:active.driverSha256};
        } catch (error) {
            active = null;
            child.kill();
            await closed;
            throw error;
        } finally { clearTimeout(timer); }
    }
    return {run, close};
}

// One store per tool case. No implicit host file fallback for sample data.
export function toolFiles(memory, session) {
    if (!memory) return physical;
    const files = new Map();
    const read = name => {
        const bytes = files.get(name);
        assert(Buffer.isBuffer(bytes), 'Missing unit input: ' + name);
        return Buffer.from(bytes);
    };
    const write = (name, bytes, encoding) => files.set(name, Buffer.from(bytes, encoding));
    function input() {
        const parts = [word(files.size)];
        for (const [name, bytes] of files) {
            const key = Buffer.from(name + '\0');
            parts.push(word(key.length), key, word(bytes?.length ?? 0xffffffff));
            if (bytes) parts.push(bytes);
        }
        return Buffer.concat(parts);
    }
    function apply(bytes) {
        const end = bytes.length - 4;
        const start = end - bytes.readUInt32LE(end);
        assert(start >= 0);
        let at = start;
        const length = () => { const n = bytes.readUInt32LE(at); at += 4; return n; };
        while (at < end) {
            const n = length(), name = bytes.toString('utf8', at, at+n);
            at += n;
            const size = length();
            if (size === 0xffffffff) files.delete(name);
            else if (size === 0xfffffffe) files.set(name, null);
            else { write(name, bytes.subarray(at, at+size)); at += size; }
        }
        assert.equal(at, end);
        return bytes.subarray(0, start);
    }
    return {
        memory:true,
        async batch(tool, args, timeout) {
            const result = await session.run(tool, args, input(), timeout);
            return {...result, stdout:apply(result.stdout).toString()};
        },
        freshEvidence: (_,args) => args[1],
        hashFile: name => createHash('sha256').update(read(name)).digest('hex').toUpperCase(),
        fs: {
            realpathSync: fs.realpathSync, constants:fs.constants,
            existsSync:name => files.has(name),
            readFileSync:read, writeFileSync:write, statSync:name => ({size:read(name).length}),
            mkdirSync:name => files.set(name,null), unlinkSync:name => assert(files.delete(name)),
            copyFileSync(source, target) { assert(!files.has(target)); write(target, read(source)); },
            readdirSync:dir => [...files.keys()].filter(n => path.dirname(n) === dir).map(n => path.basename(n))
        }
    };
}
