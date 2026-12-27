import { execFileSync } from 'node:child_process';
import { fileURLToPath } from 'node:url';
import path from 'node:path';
import fs from 'node:fs';

// Use the native build selector for standalone CMake/CTest test calls too.
const root = fileURLToPath(new URL('../../', import.meta.url));
const selected = process.env.NTVDM_CMAKE_BIN;
const bin = selected && path.isAbsolute(selected) && ['cmake.exe', 'ctest.exe'].every(
    tool => fs.existsSync(path.join(selected, tool))) ? selected : execFileSync(process.env.ComSpec || 'cmd.exe',
    ['/d', '/u', '/c', 'tools\\build\\select-cmake.cmd print'],
    { cwd: root, encoding: 'utf16le', windowsVerbatimArguments: true, windowsHide: true }).trim();
export const cmake = path.join(bin, 'cmake.exe');
export const ctest = path.join(bin, 'ctest.exe');
