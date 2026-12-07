import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { cmdLine, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson }
    from '../../observation/fixture-process.mjs';

const { Case, SdkArchive, OutputRoot, Rmm, Driver, Listing } = fixtureOptions(
    ['Case', 'SdkArchive', 'OutputRoot'], ['Rmm', 'Driver', 'Listing']);
assert(['rmm', 'ios', 'compat'].includes(Case), 'Expected rmm, ios or compat');
assert(Case === 'compat' ? Driver && Listing : !Driver && !Listing, 'Supply the matching driver and listing only for compat');
assert.equal(Boolean(Rmm), Case === 'rmm', 'Specify original RMM.PDR only for the rmm test');
const original = Rmm && fs.realpathSync(Rmm);
const originalHash = original && hashFile(original);
if (original) {
    assert.equal(originalHash, '209F29406247807C4193BFC443661A003B69F9391C11BB0B4E4F8A60AEFBE2B0',
        'Expected the admitted original RMM.PDR');
}
const out = freshEvidence('OutputRoot', ['--output-root', OutputRoot]);
const archive = fs.realpathSync(SdkArchive);
const script = path.join(repo, 'tools/test/build-win95-machine-tests.cmd');
const build = await runOwned(process.env.ComSpec || 'cmd.exe',
    ['/d', '/v:off', '/s', '/c', cmdLine(script, [archive, Case])],
    { stdout: path.join(out, 'build.txt'), stderr: path.join(out, 'build.stderr'), windowsVerbatimArguments: true,
        timeout: 180000 });
assert.equal(build.exit, 0, 'Machine fixture build failed: ' + path.join(out, 'build.txt'));
const cache = path.join(repo, 'build/.ninja/win95-machine-tests');
const tester = path.join(cache, 'win95-machine-tests.exe');
const payload = Driver ? fs.realpathSync(Driver) : path.join(cache, Case + '.bin');
const listing = Listing && fs.realpathSync(Listing);
const inputs = original ? [original] : listing ? [writeCompatOffsets(listing, payload, out)] : [];
const report = path.join(out, 'test.txt');
const execution = await runOwned(tester, [Case, payload, ...inputs],
    { stdout: report, stderr: report + '.err', timeout: 30000 });
assert.equal(execution.exit, 0, 'Instruction fixture failed: ' + report + '.err');
if (original) assert.equal(hashFile(original), originalHash, 'Original RMM changed');
const result = fs.readFileSync(report, 'utf8').trim();
const details = Case === 'rmm' ? undefined : JSON.parse(result);
if (details) assert.equal(details.result, 'pass');
else assert.match(result, /^PASS real adapter instructions:/);
writeJson(path.join(out, 'receipt.json'), { case: Case, sdkArchiveSha256: hashFile(archive),
    fixtureSha256: hashFile(tester), payloadSha256: hashFile(payload), originalSha256: originalHash || undefined,
    listingSha256: listing ? hashFile(listing) : undefined,
    build, execution, result: details ?? result });
console.log(result);

function writeCompatOffsets(listing, driver, output) {
    const names = ['request', 'ios_prepare', 'k_counter', 'k_return_hook', 'multiplex', 'd_read_vector', 'd_swap',
        'd_int19', 'lpt_strategy', 'lpt_interrupt', 'com_interrupt', 'k_int16_entry', 'collect_rmd',
        'd_int13', 'a_bios_a20_callback', 'rmd_ready', 'r_count', 'r_himem_header', 'interrupt', 'a_versions'];
    const offsets = new Map();
    let pending = [];
    for (const line of fs.readFileSync(listing, 'utf8').split(/\r?\n/)) {
        const label = line.slice(40).trim().match(/^([A-Za-z_]\w*):?(?:\s+(?:db|dw|dd|times)\b|:$)/);
        if (label) pending.push(label[1]);
        const address = line.match(/^\s*\d+\s+([0-9A-F]{8})\s/);
        if (!address) continue;
        for (const name of pending) offsets.set(name, parseInt(address[1], 16));
        pending = [];
    }
    const length = fs.statSync(driver).size;
    const data = Buffer.alloc(names.length * 4);
    for (const [index, name] of names.entries()) {
        const address = offsets.get(name);
        assert(address !== undefined && address < length, 'Missing or invalid COMPAT95 symbol: ' + name);
        data.writeUInt32LE(address, index * 4);
    }
    const file = path.join(output, 'compat-offsets.bin');
    fs.writeFileSync(file, data, { flag: 'wx' });
    return file;
}
