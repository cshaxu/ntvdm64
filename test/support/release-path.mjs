import path from 'node:path';

export function addonPath(root, file) {
    const group = /^(VDMBOOT[.](COM|PIF)|VDMFAT[.]DLL)$/i.test(file) ? 'vdmboot'
        : /^(PEHOOK16[.]EXE|.+[.](386|DRV|DLL))$/i.test(file) ? 'drivers' : 'tools';
    return path.join(root, 'addon.' + group, file);
}
