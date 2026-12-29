import { execFileSync } from 'node:child_process';
import path from 'node:path';
import { verifyVolumes } from '../../../test/addon/vdmboot/volumes.mjs';
const dir = path.resolve('build/.ninja/addon-vdmfat-x64');
await verifyVolumes(path.join(dir, 'vdmfat-contract.exe'), path.join(dir, 'VDMFAT.dll'),
    (file, args, timeout) => execFileSync(file, args, {timeout, stdio:'inherit'}));
console.log('PASS VDMFAT x64 622/330');
