import fs from 'node:fs';
import path from 'node:path';
import { verifyVolumes } from '../../../test/addon/vdmboot/volumes.mjs';
const dir = path.resolve('build/.ninja/addon-vdmfat-x64');
await verifyVolumes(path.join(dir, 'vdmfat-contract.exe'), path.join(dir, 'VDMFAT.dll'), fs.mkdtempSync(path.resolve('build/p181/fat-')));
console.log('PASS VDMFAT x64 622/330');
