import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { pathToFileURL } from 'node:url';
import { crc32, deflateSync } from 'node:zlib';
import { buildOwnedPath, fixtureOptions, runOwned } from './fixture-process.mjs';

export async function captureNtmonLiveView({ Probe, Observer, WorkerId, OutputRoot }) {
    const root = fs.realpathSync(OutputRoot);
    assert.equal(buildOwnedPath(OutputRoot).toLowerCase(), root.toLowerCase(), 'Capture output must be build-owned');
    assert(Number.isInteger(WorkerId) && WorkerId > 0 && WorkerId <= 0xffffffff, 'Expected valid worker PID');
    const probe = fs.realpathSync(Probe);
    const observer = fs.realpathSync(Observer);
    const prefix = path.join(root, 'ntmon');
    const report = path.join(root, 'ntmon-render.txt');
    const views = ['main', 'modal'];
    for (const file of [report, ...views.flatMap(view => ['.bmp', '.png'].map(ext => prefix + '-' + view + ext))]) {
        assert(!fs.existsSync(file), 'Capture evidence already exists: ' + file);
    }
    const result = await runOwned(observer, [probe, path.dirname(probe), report, String(WorkerId), prefix,
        '--observation-timeout-ms', '10000'], { cwd: path.dirname(probe), stdout: report + '.stdout', timeout: 15000,
        env: { ...process.env, MVDM_OBSERVER_PRIVATE_DESKTOP: '1' } });
    const status = fs.readFileSync(report, 'utf8').split(/\r?\n/);
    assert(result.exit === 0 && status.includes('result=exited') && status.includes('exit=0x00000000') &&
        fs.readFileSync(report + '.console.txt', 'utf8').includes('PASS live NTSRV'), 'Live NTMON rendering failed');
    for (const view of views) {
        const stem = prefix + '-' + view;
        fs.writeFileSync(stem + '.png', encodeCellBitmap(fs.readFileSync(stem + '.bmp')), { flag: 'wx' });
    }
    console.log('PASS actual NTMON Console cell and color captures');
}

function encodeCellBitmap(bitmap) {
    const width = 800, height = 500, header = 54, stride = width * 4;
    assert(bitmap.length === header + stride * height && bitmap.toString('ascii', 0, 2) === 'BM' &&
        bitmap.readUInt32LE(2) === bitmap.length && bitmap.readUInt32LE(10) === header &&
        bitmap.readUInt32LE(14) === 40 && bitmap.readInt32LE(18) === width && bitmap.readInt32LE(22) === -height &&
        bitmap.readUInt16LE(26) === 1 && bitmap.readUInt16LE(28) === 32 && bitmap.readUInt32LE(30) === 0,
        'Unexpected NTMON cell bitmap format');
    const rows = Buffer.alloc(height * (1 + width * 3));
    for (let y = 0; y < height; ++y) {
        const start = header + y * stride;
        const row = 1 + y * (1 + width * 3);
        for (let x = 0; x < width; ++x) {
            const from = start + x * 4, to = row + x * 3;
            rows[to] = bitmap[from + 2];
            rows[to + 1] = bitmap[from + 1];
            rows[to + 2] = bitmap[from];
        }
    }
    const description = Buffer.alloc(13);
    description.writeUInt32BE(width, 0);
    description.writeUInt32BE(height, 4);
    description[8] = 8;
    description[9] = 2;
    return Buffer.concat([Buffer.from('89504e470d0a1a0a', 'hex'), chunk('IHDR', description),
        chunk('IDAT', deflateSync(rows)), chunk('IEND', Buffer.alloc(0))]);
}

function chunk(type, bytes) {
    const result = Buffer.alloc(bytes.length + 12);
    result.writeUInt32BE(bytes.length, 0);
    result.write(type, 4, 4, 'ascii');
    bytes.copy(result, 8);
    result.writeUInt32BE(crc32(result.subarray(4, -4)), bytes.length + 8);
    return result;
}

if (process.argv[1] && import.meta.url === pathToFileURL(process.argv[1]).href) {
    const options = fixtureOptions(['Probe', 'Observer', 'WorkerId', 'OutputRoot']);
    await captureNtmonLiveView({ ...options, WorkerId: Number(options.WorkerId) });
}
