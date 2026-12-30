import fs from 'node:fs';
import path from 'node:path';
import { checkedPath } from './output-path.mjs';

// NTDOS and the Win16 loader cannot traverse a repository whose parent
// has no 8.3 alias. Give only such inputs a guest-readable working name.
export function guestPayload(work, source, alias = path.basename(source)) {
    if (/^[a-z]:\\(?:[a-z0-9_~-]{1,8}(?:\.[a-z0-9_~-]{1,3})?\\)*[a-z0-9_~-]{1,8}\.[a-z0-9_~-]{1,3}$/i.test(source))
        return source;
    const target = checkedPath(path.join(work, alias));
    fs.copyFileSync(source, target, fs.constants.COPYFILE_EXCL);
    return target;
}
