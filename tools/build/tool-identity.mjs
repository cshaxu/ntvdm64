import fs from 'node:fs';
import path from 'node:path';

// Installed tools identify the execution environment. Do not stream their
// images as source inputs. File ID and change time also see replacement
// when a package manager preserves length and last-write time.
export function toolIdentity(file) {
    const name = path.resolve(file);
    const stat = fs.lstatSync(name, {bigint:true});
    if (!stat.isFile() || fs.realpathSync.native(name).toLowerCase() !== name.toLowerCase())
        throw Error('Invalid tool path: ' + name);
    return [name, stat.dev, stat.ino, stat.size, stat.mtimeNs, stat.ctimeNs].map(String);
}
