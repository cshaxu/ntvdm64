import assert from 'node:assert/strict';
import fs from 'node:fs';
import { fixtureOptions, freshEvidence, hashFile } from '../../support/fixture-process.mjs';
import { buildMachine, runMachine } from '../../addon/machine/machine.mjs';

const sampleOptions = new Map([['--kernel', []], ['--non-kernel', []]]);
const remaining = [];
const args = process.argv.slice(2);
for (let i = 0; i < args.length; i += 2) {
    const group = sampleOptions.get(args[i]);
    if (!group) remaining.push(...args.slice(i, i + 2));
    else {
        assert(args[i + 1] && !args[i + 1].startsWith('--'), 'Expected sample path after ' + args[i]);
        group.push(fs.realpathSync(args[i + 1]));
    }
}
const { Case, SdkArchive, OutputRoot, Rmm, Driver, Listing, Vmm } = fixtureOptions(
    ['Case', 'SdkArchive', 'OutputRoot'], ['Rmm', 'Driver', 'Listing', 'Vmm'], remaining);
assert(['rmm', 'ios', 'compat', 'krnl', 'pdb'].includes(Case), 'Expected rmm, ios, compat, krnl or pdb');
assert(['compat', 'krnl'].includes(Case) ? Driver && Listing : !Driver && !Listing,
    'Supply the matching driver and listing only for compat or krnl');
const kernels = sampleOptions.get('--kernel');
const nonKernels = sampleOptions.get('--non-kernel');
const samples = [...kernels, ...nonKernels];
if (Case === 'krnl') {
    assert(kernels.length >= 6 && nonKernels.length >= 3, 'Expected at least six kernel and three ordinary NE samples');
    assert.equal(new Set(samples.map(file => file.toLowerCase())).size, samples.length, 'Sample paths must be distinct');
} else assert.equal(samples.length, 0, 'Launch samples apply only to krnl');
assert.equal(Boolean(Rmm), Case === 'rmm', 'Specify original RMM.PDR only for the rmm test');
assert.equal(Boolean(Vmm), Case === 'pdb', 'Specify the expanded original VMM32 only for the pdb test');
const inputImage = Rmm || Vmm;
const original = inputImage && fs.realpathSync(inputImage);
const originalHash = original && hashFile(original);
if (Rmm) {
    assert.equal(originalHash, '209F29406247807C4193BFC443661A003B69F9391C11BB0B4E4F8A60AEFBE2B0',
        'Expected the admitted original RMM.PDR');
}
if (Vmm) {
    assert.equal(originalHash, 'BAE0A8C385DA1E1E5F0DF920E54ED0FCB72EF1255234763B7AA8A0A643AF1C0C',
        'Expected the admitted original expanded VMM32');
}
const out = freshEvidence('OutputRoot', ['--output-root', OutputRoot]);
const archive = fs.realpathSync(SdkArchive);
const build = await buildMachine(archive, out);
const { result } = await runMachine({ Case, Driver, Listing, kernels, samples, original, originalHash, out, archive, build });
console.log(typeof result === 'string' ? result : JSON.stringify(result));
