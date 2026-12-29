import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { checkedPath, current, identity } from '../../support/output-path.mjs';
import { hashBytes, hashFile, repo, writeJson } from '../../support/fixture-process.mjs';
import { win3Archive } from './verify-media.mjs';

function digest(rows) {
    return hashBytes(Buffer.from(JSON.stringify(rows)));
}

function inventory(dir) {
    const rows = [];
    function visit(base) {
        for (const entry of fs.readdirSync(path.join(dir, base), { withFileTypes: true })) {
            const name = path.join(base, entry.name);
            assert(!entry.isSymbolicLink() && (entry.isFile() || entry.isDirectory()), name);
            rows.push([name, entry.isFile() ? hashFile(path.join(dir, name)) : null]);
            if (entry.isDirectory()) visit(name);
        }
    }
    visit('');
    return digest(rows.sort(([a], [b]) => a < b ? -1 : a > b ? 1 : 0));
}

// Under the suite lock only successful SETUP may publish a tree. Readers copy it.
export function installation(v, tree, { sourceRuntime, observer, release, bootDisk }) {
    const root = checkedPath(path.join(current, 'win3-proofs', v), { mkdir: true });
    const cached = checkedPath(path.join(root, 'installed'));
    const proof = checkedPath(path.join(root, 'proof.json'));
    const tools = path.dirname(observer);
    let owner, contents;
    function inputs() {
        const files = [
            win3Archive(v), win3Archive('32'), observer,
            ...(v === '30' ? [path.join(import.meta.dirname,'../tools/win-path/verify-relocation.mjs'),
                ...['WINPATH','PIF','GRP','LNK','REG'].map(n => path.join(release,n+'.EXE'))] : []),
            ...['console-live-snapshot.exe','mouse-tools/surface.exe','mouse-tools/probe.exe',
                'mouse-tools/mouse-hook.dll'].map(n => path.join(tools, n)),
            ...['IO.SYS','MSDOS.SYS','COMMAND.COM'].map(n => path.join(bootDisk('dos622'), n)),
            ...['VDMBOOT.COM','VDMFAT.DLL','MOUSE.DRV','INSIGNIA.386','MLTITASK.386',
                'HASH.EXE','INI.EXE','SZDD.EXE'].map(n => path.join(release, n)),
            path.join(repo, 'assets/test/END.COM'),
            ...['APPLY.CMD','UNAPPLY.CMD'].map(n => path.join(repo, 'tools/win3x-setup', n)),
            ...['installation.mjs','verify-win3.mjs','verify-media.mjs','win3-observer.mjs',
                'w' + v + '.mjs','../observation/window-input.mjs','../observation/test-input-event.mjs',
                '../observation/runtime-package.mjs', '../tools/setup/media-inventory.mjs',
                '../../support/fixture-process.mjs', '../../support/integration-process.mjs', ...(v === '30' ? [] : ['win31-install.mjs'])]
                .map(n => path.join(import.meta.dirname, n))
        ];
        return digest([process.version, process.arch, inventory(sourceRuntime),
            ...Array.from(new Set(files), file => [path.basename(file), hashFile(file)])]);
    }

    return {
        inputs, cached,
        take(key) {
            if (!fs.existsSync(cached)) return false;
            owner = identity(cached);
            contents = inventory(cached);
            const expected = fs.existsSync(proof) ? fs.readFileSync(proof, 'utf8') : '';
            if (expected === JSON.stringify({ inputs: key, contents, owner }, null, 2) + '\n') return true;
            // Retire invalid data under this run's own cleanup root.
            fs.renameSync(cached, checkedPath(path.dirname(tree) + '-outdated'));
            return false;
        },
        seal(key, reused) {
            if (!reused) {
                contents = inventory(checkedPath(tree));
                owner = identity(tree);
                writeJson(proof, { inputs: key, contents, owner });
                fs.renameSync(tree, cached);
            }
            return contents;
        },
        release() {
            assert.equal(identity(checkedPath(cached)), owner);
            assert.equal(inventory(cached), contents, 'Reader modified installation');
        }
    };
}
