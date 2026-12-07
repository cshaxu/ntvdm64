import assert from 'node:assert/strict';
import fs from 'node:fs';
import { fixtureOptions } from '../../observation/fixture-process.mjs';

const [beforeFile, afterFile, updateFile, ...options] = process.argv.slice(2);
assert(beforeFile && afterFile && updateFile,
    'Expected before, after and update captures followed by --columns, --rows, --x and --y');
const values = fixtureOptions(['Columns', 'Rows', 'X', 'Y'], [], options);
const [columns, rows, x, y] = ['Columns', 'Rows', 'X', 'Y'].map(name => Number(values[name]));
assert([columns, rows, x, y].every(Number.isSafeInteger) && columns > 0 && rows > 0 &&
    x >= 0 && x < columns && y >= 0 && y < rows, 'Invalid geometry or pointer position');

const [before, after, update] = [beforeFile, afterFile, updateFile].map(file => fs.readFileSync(file));
const size = columns * rows * 5;
assert([before, after, update].every(data => data.length === size),
    'Captured cell extent does not match expected geometry');
const offset = (y * columns + x) * 5;
const original = before.subarray(offset, offset + 5);
const inverted = after.subarray(offset, offset + 5);
const refreshed = update.subarray(offset, offset + 5);
assert(original[0] === inverted[0] && original[1] === inverted[1] && original[4] === inverted[4] &&
    (original[2] ^ inverted[2]) === 7 && (original[3] ^ inverted[3]) === 7,
    'Target cell does not exhibit the mouse pointer inversion');
assert(refreshed.equals(inverted), 'Pointer cell did not survive the subsequent frame update');
assert(!after.equals(update), 'No frame update was observed');
console.log('PASS: NTCON pointer at (' + x + ',' + y + ') survived a changed frame');
