import path from 'node:path';

const bin = process.env.NTVDM_CMAKE_BIN ?? '';
export const cmake = path.join(bin, 'cmake.exe');
export const ctest = path.join(bin, 'ctest.exe');
