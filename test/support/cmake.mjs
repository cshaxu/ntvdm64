import { execFileSync } from 'node:child_process';
import { fileURLToPath } from 'node:url';
import path from 'node:path';

// Use the native build selector for standalone CMake/CTest test calls too.
const root = fileURLToPath(new URL('../../', import.meta.url));
const bin = execFileSync(process.env.ComSpec || 'cmd.exe',
    ['/d', '/u', '/c', 'tools\\build\\select-cmake.cmd print'],
    { cwd: root, encoding: 'utf16le', windowsVerbatimArguments: true, windowsHide: true }).trim();
export const cmake = path.join(bin, 'cmake.exe');
export const ctest = path.join(bin, 'ctest.exe');
