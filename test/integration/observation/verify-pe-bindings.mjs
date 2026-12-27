import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildOwnedPath, fixtureOptions, hashFile } from '../../support/fixture-process.mjs';
import { namedExports, namedImports32, readPe } from '../../support/pe-image.mjs';

const [mode, ...args] = process.argv.slice(2);

function exportOwners() {
    const { Image, Map: linkMap } = fixtureOptions(['Image', 'Map'], [], args);
    const pe = readPe(fs.readFileSync(Image));
    assert(pe.pe32, 'NTVDM export owners require PE32');
    const map = fs.readFileSync(linkMap, 'utf8');
    const base = /^[ \t]*Preferred load address is ([0-9a-f]+)/im.exec(map);
    assert(base && BigInt('0x' + base[1]) === pe.imageBase, 'Missing or mismatched map image base');
    const exports = namedExports(pe);
    const owners = [
        ['MGetVdmPointer', 'ExpSim32GetVDMPointer', true],
        // The public WINAPI entry preserves the legacy import ABI for WOW and VDMREDIR.
        ['call_ica_hw_interrupt', 'mvdm_public_ica_interrupt@12', true],
        ['CurrentMonitorTeb', 'CurrentMonitorTeb', false], ['ExpVdmTib', 'VdmTib', false],
        ['SelectorLimit', 'ExpSelectorLimit', false], ['ExpLdt', 'Ldt', false], ['FlatAddress', 'FlatAddress', false],
        ['pDeviceChain', 'pDeviceChain', false], ['fSeparateWow', 'fSeparateWow', false]
    ];
    for (const [name, symbol, isFunction] of owners) {
        const pattern = new RegExp('^[ \\t]*[0-9a-f]+:[0-9a-f]+[ \\t]+_' + symbol +
            '[ \\t]+([0-9a-f]+)[ \\t]+(?:(f)[ \\t]+)?', 'im');
        const owner = pattern.exec(map);
        assert(owner, 'Missing map owner ' + symbol);
        const expectedRva = Number(BigInt('0x' + owner[1]) - pe.imageBase);
        assert.equal(exports.get(name)?.rva, expectedRva, name + ' map RVA mismatch');
        assert.equal(Boolean(owner[2]), isFunction, name + ' linked function/data kind mismatch');
    }
    console.log('PASS ' + owners.length + ' original template alias/DATA export owners');
}

function win95Imports() {
    const { Image, SystemDirectory, Output } = fixtureOptions(['Image', 'SystemDirectory', 'Output'], [], args);
    const output = buildOwnedPath(Output);
    assert(!fs.existsSync(output), 'Expected fresh build evidence');
    const pe = readPe(fs.readFileSync(Image));
    const bindings = namedImports32(pe).map(({ module, imports }) => {
        assert(/^[^\\/:*?"<>|\x00-\x1f]+$/u.test(module) && !/[ .]$/.test(module), 'Invalid imported module name');
        const source = path.join(SystemDirectory, module.toUpperCase());
        const dll = readPe(fs.readFileSync(source));
        assert(dll.pe32, 'Expected PE32 provider for ' + module);
        const available = namedExports(dll);
        const missing = [...new Set(imports.filter(name => !available.has(name)))].sort();
        return { module, source, sha256: hashFile(source).toLowerCase(), imports, missing };
    });
    const result = { passed: bindings.every(row => row.missing.length === 0),
        imageSha256: hashFile(Image).toLowerCase(), bindings };
    fs.writeFileSync(output, JSON.stringify(result, null, 2) + '\n', { flag: 'wx' });
    console.log(JSON.stringify(result));
    assert(result.passed, 'Missing named Win95 import');
}

try {
    const checks = new Map([['ntvdm-exports', exportOwners], ['win95-imports', win95Imports]]);
    assert(checks.has(mode), 'Expected ntvdm-exports or win95-imports');
    checks.get(mode)();
} catch (error) {
    console.error('FAIL PE binding check: ' + error.message);
    process.exitCode = 1;
}
