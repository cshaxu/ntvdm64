import assert from 'node:assert/strict';
import fs from 'node:fs';
import { setTimeout as delay } from 'node:timers/promises';

export async function verifyPrintOutput(normal, cancelled) {
    const deadline = Date.now() + 5000;
    do {
        let bytes;
        try { bytes = fs.readFileSync(normal); } catch (error) {
            if (!['ENOENT', 'EACCES', 'EBUSY'].includes(error.code)) throw error;
        }
        if (bytes?.toString('ascii', 0, 5) === '%PDF-' && /%%EOF\s*$/.test(bytes.subarray(-1024).toString('ascii'))) {
            assert(!fs.existsSync(cancelled), 'Cancelled document unexpectedly produced a PDF');
            return;
        }
        await delay(50);
    } while (Date.now() < deadline);
    throw new Error('Normal document did not produce a complete PDF: ' + normal);
}
