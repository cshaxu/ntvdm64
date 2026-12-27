import fs from 'node:fs';
import path from 'node:path';
import { hashFile } from '../../../support/fixture-process.mjs';

export function inventory(dir) {
    const result = {};
    for (const entry of fs.readdirSync(dir, { recursive: true, withFileTypes: true })) {
        const file = path.join(entry.parentPath, entry.name);
        result[path.relative(dir, file).toLowerCase()] = entry.isDirectory() ? '/' : hashFile(file);
    }
    return result;
}
