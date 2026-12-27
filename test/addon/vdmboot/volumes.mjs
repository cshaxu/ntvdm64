import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { shortRoot, withScratchDirectory } from '../../support/output-path.mjs';

// The resident packet takes at most 127 OEM bytes including the alias path.
export async function verifyVolumes(vdmfat, vdd, checkExit, output) {
    if (!output)
        return withScratchDirectory('vdmfat', root => verifyVolumes(vdmfat, vdd, checkExit, root), shortRoot());
    for (const version of ['622', '330']) {
        const volume = path.join(output, 'vdmfat-' + version);
        fs.mkdirSync(path.join(volume, 'DIR'), { recursive: true });
        // Synthetic layout markers only, never executed as guest programs.
        const io = Buffer.alloc(40774), kernel = Buffer.alloc(11);
        kernel[0] = 0xe9;
        if (version === '330') {
            io[0] = 0xfa;
            io.write('3.30', 8165);
            kernel.write('BUG ', 6);
        } else {
            io[0] = 0xe9;
            io.set([6, 22], 3);
            kernel.set([6, 22], 9);
        }
        const data = Buffer.alloc(71 * 512 + 13);
        for (let i = 0; i < data.length; ++i) data[i] = i >> 9;
        const files = [['IO.SYS', io], ['MSDOS.SYS', kernel],
            ['COMMAND.COM', Buffer.alloc(11)], ['DIR/DATA.BIN', data]];
        for (const [file, bytes] of files)
            fs.writeFileSync(path.join(volume, file), bytes, { flag: 'wx' });
        const alias = volume + '-alias';
        fs.symlinkSync(volume, alias, 'junction');
        try {
            await checkExit(vdmfat, [vdd, volume, version, alias], 30000, 'VDMFAT layout or writeback failed: ' + volume);
        } finally {
            fs.unlinkSync(alias);
        }
        // Only the explicit host edit and the committed 13-byte tail may survive unload.
        data[0] = 0x48;
        data.fill(0xa5, 71 * 512);
        for (const [file, bytes] of files)
            assert.deepEqual(fs.readFileSync(path.join(volume, file)), bytes, 'Unexpected host contents: ' + file);
    }
}
