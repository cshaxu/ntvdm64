import assert from 'node:assert/strict';
import { createHash } from 'node:crypto';
import { spawnSync, execFileSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';
import { freshEvidence, hashFile } from '../../support/fixture-process.mjs';

const physical = { fs, freshEvidence, hashFile, spawnSync, execFileSync };
export const driverFor = tool => path.resolve(path.dirname(tool), '..', path.parse(tool).name + '-cases.exe');

function word(value) {
    const bytes = Buffer.alloc(4);
    bytes.writeUInt32LE(value);
    return bytes;
}

// One store per tool case. No implicit host file fallback for sample data.
export function toolFiles(memory) {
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
    function run(tool, args, options, batch = false) {
        const prefix = batch ? ['--files'] : ['--files', '0'];
        const result = spawnSync(driverFor(tool), [...prefix, ...args], {
            // The supervisor owns the invisible console. CREATE_NO_WINDOW
            // would allocate a separate console host for each synchronous batch.
            ...options, windowsHide: !process.env.NTVDM_SUITE_DESKTOP || process.env.NTVDM_UNIT_REPORT !== 'stdout',
            input:input(), stdio:'pipe', encoding:'buffer', maxBuffer:16*1024*1024
        });
        if (result.error) throw result.error;
        assert(result.status >= 0 && result.status <= 255 && result.stdout.length >= 4,
            'Invalid unit response from ' + tool + ' ' + args.join(' ') + '\n' + result.stderr);
        result.stdout = apply(result.stdout);
        if (options.encoding) result.stdout = result.stdout.toString(options.encoding);
        return result;
    }
    return {
        memory:true, spawnSync:run,
        execFileSync(tool, args, options) {
            const result = run(tool,args,options);
            if (result.status) throw Object.assign(new Error(String(result.stderr)), result);
            return result.stdout;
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
