import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { checkedPath } from '../../test/support/output-path.mjs';

// Only the fixed installation prefix and its NUL-terminated suffix are data.
// Keep each slot's extent so COM and Win16 instruction and data offsets stay fixed.
const prefix = '@'.repeat(100);
export function bindInstall(install, name) {
    assert(/^[a-z]:[\\/][a-z0-9_ .:\\/-]+$/i.test(install) && install.length <= prefix.length,
        'Invalid DOS installation prefix');
    assert(/^[a-z0-9_-]+\.(com|exe)$/i.test(name));
    const image = fs.readFileSync(path.join(import.meta.dirname, '../../assets/test', name.endsWith('.COM') ? 'dos' : 'win16', name));
    let at = image.indexOf(prefix);
    assert(at >= 0, 'Missing installation prefix in ' + name);
    while (at >= 0) {
        const end = image.indexOf(0, at + prefix.length);
        assert(end >= 0);
        image.write(install, at, 'ascii');
        image.copyWithin(at + install.length, at + prefix.length, end);
        image.fill(0, end - prefix.length + install.length, end);
        at = image.indexOf(prefix, end + 1);
    }
    return image;
}

// NUL-terminated fields in the Win16 test images occupy 128 bytes.
export function bindFields(image, fields) {
    for (const [name, value] of Object.entries(fields)) {
        const marker = '@' + name + '@';
        const pos = image.indexOf(marker);
        assert(pos >= 0 && pos + 128 <= image.length && pos === image.lastIndexOf(marker), name);
        assert(typeof value === 'string' && value.length < 128 && !/[^ -~]/.test(value), name);
        image.fill(0, pos, pos + 128).write(value, pos, 'ascii');
    }
    return image;
}

export function stageDos(install, directory, name) {
    fs.writeFileSync(checkedPath(path.join(directory, name), { cache: true }), bindInstall(install, name));
}

if (import.meta.main) {
    const [install, directory, ...names] = process.argv.slice(2);
    assert(names.length);
    for (const name of names) stageDos(install, directory, name);
}
