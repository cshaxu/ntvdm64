import assert from 'node:assert/strict';
import { createHash } from 'node:crypto';
import fs from 'node:fs';
import path from 'node:path';

const [mode, root, ...options] = process.argv.slice(2);
const ordinary = options[0] === '--ordinary';

function words(bytes, count, start = 0) {
    return Array.from({ length: count }, (_, index) => bytes.readUInt32LE(start + index * 4));
}

function equal(left, right) {
    return left.length === right.length && left.every((value, index) => value === right[index]);
}

function read(name, size) {
    const bytes = fs.readFileSync(path.join(root, name));
    assert.equal(bytes.length, size, 'Incomplete ' + name + ' witness');
    return bytes;
}

function hasExactName(file) {
    return fs.readdirSync(path.dirname(file)).includes(path.basename(file));
}

function dataMatches(file) {
    return fs.statSync(file, { throwIfNoEntry: false })?.isFile() === true &&
        fs.readFileSync(file).equals(Buffer.from('LFN-data'));
}

function files() {
    const bytes = read('LFNTEST.BIN', 7204);
    assert(equal(words(bytes, 2), [0x314e464c, 7]), 'Unsupported file witness');
    const fields = ('opened error wrote writeCount seek read readCount matched closed ' +
        'duplicateClose duplicateError reopened').split(' ');
    const [guestACP, guestOEM] = words(bytes, 2, 7196);
    const nlsFile = path.join(root, 'LFNCP.BIN');
    const originalGuestNls = fs.existsSync(nlsFile) ? words(read('LFNCP.BIN', 32), 8) : null;
    // This installed guest maps CP936 byte 0x80 to U+0080 in both code pages.
    const originalGuestNlsConfirmed = !!originalGuestNls &&
        equal(originalGuestNls, [2, 0x4e2d, 0x6587, 1, 0x80, 0, 1, 0x80]);
    const names = ['LFNSHORT.TMP', 'Long file name.tmp', ' LEAD.TMP', '\u4e2d\u6587 long.tmp',
        null, null, originalGuestNlsConfirmed ? 'Euro \u0080.tmp' : 'Euro \u20ac.tmp'];
    const cases = names.map((name, index) => {
        const values = words(bytes, 12, 48 + index * 48);
        const row = Object.fromEntries(fields.map((key, item) => [key, values[item]]));
        if (name === null) return { ...row, passed: !row.opened && row.error === (index === 4 ? 3 : 2) };
        const file = path.join(root, 'WINDOWS', name);
        const exactNameExists = hasExactName(file);
        const actualBytesMatch = exactNameExists && dataMatches(file);
        const apiPassed = equal(values, [1,0,1,8,0,1,8,1,1,0,6,1]);
        return { ...row, expectedName: name, exactNameExists, actualBytesMatch, apiPassed,
            passed: apiPassed && actualBytesMatch };
    });
    const bounds = words(bytes, 4, 7124);
    const protections = words(bytes, 14, 7140);
    const protectionUnchanged = protections[5] === 1 && equal(protections.slice(0, 7), protections.slice(7));
    const boundsPassed = equal(bounds, [0,87,87,206]);
    const charsetFixtureApplicable = guestACP === 936;
    const fileCasesPassed = charsetFixtureApplicable && cases.every(row => row.passed);
    const allPassed = fileCasesPassed && originalGuestNlsConfirmed &&
        (ordinary ? bounds.every(value => value === 0xffffffff) : boundsPassed && protectionUnchanged);
    return { reportBytes: bytes.length, reportSha256: createHash('sha256').update(bytes).digest('hex'),
        guestACP, guestOEM, charsetFixtureApplicable, cases, bounds, boundsPassed, originalGuestNls,
        originalGuestNlsConfirmed, protectionUnchanged, ordinaryBuild: ordinary, fileCasesPassed, allPassed };
}

function directories() {
    const rows = words(read('LFNDIR.BIN', 128), 32);
    const shortName = fs.readFileSync(path.join(root, 'LFNDIRSN.BIN'), 'ascii');
    const validShortName = /^C:\\[A-Z0-9_$~.-]{1,12}$/i.test(shortName);
    const expected = { 0:1, 1:0, 2:1, 3:1, 4:1, 5:0, 6:1, 7:0, 8:1, 9:1, 10:1, 11:16, 12:1, 13:18,
        14:0, 15:145, 16:1, 17:1, 19:1, 20:1, 21:0, 23:1, 24:1, 25:0, 26:1, 27:0, 28:0, 30:3, 31:1 };
    const checks = Object.fromEntries(Object.entries(expected).map(([index, value]) => [index, rows[index] === value]));
    const name = path.join(root, '\u4e2d\u6587 long directory');
    const inRange = length => length > 0 && length < 260;
    const enumerationCount = rows[29] & 65535;
    Object.assign(checks, {
        shortPathLength: inRange(rows[18]),
        currentDirectoryLength: inRange(rows[22]),
        enumerationEnd: rows[29] >>> 16 === 18,
        enumerationCount: enumerationCount >= 2 && enumerationCount <= 4,
        exactDirectoryName: hasExactName(name),
        exactChildren: (fs.statSync(name, { throwIfNoEntry: false })?.isDirectory() ?? false) &&
            equal(fs.readdirSync(name).sort(), ['Relative long child', 'data.tmp']),
        payload: dataMatches(path.join(name, 'data.tmp')),
        shortAliasPayload: validShortName && dataMatches(path.join(root, shortName.slice(3), 'data.tmp')),
        obsoleteAliasAbsent: !fs.existsSync(path.join(root, 'DIRTST~1')),
        intermediateAbsent: !fs.existsSync(path.join(root, 'Temporary long directory'))
    });
    return { rows, checks, passed: Object.values(checks).every(Boolean) };
}

function lifetime() {
    const values = words(read('LFNEXIT.BIN', 80), 20);
    const cases = ['normal exit', 'terminated'].map((mode, index) => {
        const fields = values.slice(index * 10, (index + 1) * 10);
        return { mode, fields, passed: equal(fields, [1,0,32,1,0,index === 0 ? 36 : 99,1,1,1,1]) };
    });
    const file = path.join(root, 'WINDOWS', 'Exit cleanup long.tmp');
    const exactName = hasExactName(file);
    const bytesMatch = exactName && dataMatches(file);
    return { cases, exactName, bytesMatch, passed: bytesMatch && cases.every(row => row.passed) };
}

function paths() {
    const values = words(read('LFNPATH.BIN', 104), 26);
    const [previousDirectoryLength, setDirectory] = values;
    const cases = ['Relative long.tmp', 'Drive relative.tmp', 'Root relative.tmp'].map((name, index) => {
        const fields = values.slice(2 + 8 * index, 10 + 8 * index);
        const file = path.join(root, 'WINDOWS', name);
        const exactName = hasExactName(file);
        const bytesMatch = exactName && dataMatches(file);
        return { name, fields, exactName, bytesMatch, passed: equal(fields, [1,0,1,1,1,1,1,1]) && bytesMatch };
    });
    return { previousDirectoryLength, setDirectory, cases,
        passed: previousDirectoryLength > 0 && previousDirectoryLength < 260 && setDirectory === 1 &&
            cases.every(row => row.passed) };
}

function filetimeText(value) {
    const micros = value / 10n;
    const date = new Date(Date.UTC(1601, 0, 1) + Number(micros / 1000n));
    const remainder = micros % 1000000n;
    return date.toISOString().slice(0, 19).replace('T', ' ') +
        (remainder ? '.' + remainder.toString().padStart(6, '0') : '');
}

function timestamps() {
    const bytes = fs.readFileSync(path.join(root, 'FTIME16.BIN'));
    const size = new Map([['FT17', 342], ['FT18', 362]]).get(bytes.toString('ascii', 0, 4));
    assert(size && bytes.length === 8 + 3 * size && bytes.readUInt32LE(4) === 3,
        'Missing or incomplete timestamp report');
    const rows = ['DDEML.DLL', 'MCICDA.DRV', 'WINASPI.DLL'].map((name, index) => {
        const row = bytes.subarray(8 + index * size, 8 + (index + 1) * size);
        const [handle, conversionSucceeded] = words(row, 2);
        const findFileTime = row.readBigUInt64LE(28);
        const localFileTime = row.readBigUInt64LE(326);
        const dosOpenError = row.readUInt16LE(334), dosTimeError = row.readUInt16LE(336);
        const time = row.readUInt16LE(338), date = row.readUInt16LE(340);
        const pad = value => String(value).padStart(2, '0');
        const dosTime = (1980 + (date >> 9)) + '-' + pad((date >> 5) & 15) + '-' + pad(date & 31) +
            ' ' + pad(time >> 11) + ':' + pad((time >> 5) & 63) + ':' + pad((time & 31) * 2);
        const output = { name, handle, conversionSucceeded, findFileTime, localFileTime,
            findTime: filetimeText(findFileTime), localTime: filetimeText(localFileTime), dosOpenError, dosTimeError, dosTime };
        let consistent = false;
        if (size === 362) {
            const dosConversionError = row.readUInt16LE(342);
            const dosAsFileTime = row.readBigUInt64LE(344);
            const dosConversionLocalSucceeded = row.readUInt16LE(352);
            const dosConvertedLocal = row.readBigUInt64LE(354);
            consistent = dosConversionError === 0 && dosConversionLocalSucceeded === 1 &&
                dosAsFileTime === findFileTime && dosConvertedLocal === localFileTime;
            Object.assign(output, { dosConversionError, dosAsFileTime, dosConversionLocalSucceeded, dosConvertedLocal,
                dosConvertedLocalTime: filetimeText(dosConvertedLocal) });
        }
        return { ...output, consistent, queriesSucceeded: handle !== 0xffffffff && conversionSucceeded === 1 &&
            !dosOpenError && !dosTimeError && consistent };
    });
    return { rows, queriesSucceeded: rows.every(row => row.queriesSucceeded) };
}

function concurrent() {
    const [expected, wait, enumerations, enumerationError, attributes, attributeError,
        contentionsBefore, contentionsAfter] = words(read('LFNCONC.BIN', 32), 8);
    return { expected, wait, enumerations, enumerationError, attributes, attributeError,
        contentionsBefore, contentionsAfter, contentions: (contentionsAfter - contentionsBefore) >>> 0,
        passed: expected === 256 && wait === 0 && contentionsAfter !== 0xffffffff && enumerations === expected &&
            attributes === expected && enumerationError === 0 && attributeError === 0 };
}

const checks = new Map([
    ['files', [files, 'allPassed']], ['directories', [directories, 'passed']],
    ['concurrent', [concurrent, 'passed']],
    ['lifetime', [lifetime, 'passed']], ['paths', [paths, 'passed']], ['timestamps', [timestamps, 'queriesSucceeded']]
]);
try {
    assert(root && checks.has(mode) && (options.length === 0 || (mode === 'files' && ordinary && options.length === 1)),
        'Usage: node read-result.mjs files|directories|concurrent|lifetime|paths|timestamps DRIVE_ROOT [--ordinary]');
    const [check, verdict] = checks.get(mode);
    const result = check();
    console.log(JSON.stringify(result, (_, value) => typeof value === 'bigint' ? JSON.rawJSON(value.toString()) : value, 2));
    process.exitCode = result[verdict] ? 0 : 1;
} catch (error) {
    console.error(error.message);
    process.exitCode = 1;
}
