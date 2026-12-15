import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, hashFile, repo, writeJson } from '../../support/fixture-process.mjs';
import { observeDos, stageDos } from './observe-private-dos.mjs';
const { PackageRoot, Driver, Logo95, Logo98, LogoMe, OutputRoot, Probe } =
    fixtureOptions(['PackageRoot', 'Driver', 'Logo95', 'Logo98', 'OutputRoot'], ['LogoMe', 'Probe']);
const out = freshEvidence('OutputRoot', ['--output-root', OutputRoot]);
const probe = Probe ? path.resolve(Probe) : path.join(repo, 'build/.ninja/addon/w9xcore-sys-logo-tests/LOGOTEST.COM');
const cases = [];
for (const [name, input, valid] of [
    ['win95', fs.readFileSync(Logo95), true], ['win98', fs.readFileSync(Logo98), true],
    ...(LogoMe ? [['winme', fs.readFileSync(LogoMe), true]] : []),
    ['exec', fs.readFileSync(LogoMe ?? Logo95), true],
    ['truncated', fs.readFileSync(Logo98).subarray(0, 129077), false], ['invalid', Buffer.alloc(129080), false]
]) {
    const log = path.join(out, name); fs.mkdirSync(log);
    await stageDos(PackageRoot, [probe], async (stage, binary) => {
        const drive = path.join(stage, 'drivec'); fs.mkdirSync(drive);
        fs.writeFileSync(path.join(stage, 'ntvdm64.ini'), '[Drives]\r\nC=' + drive + '\r\n');
        fs.writeFileSync(path.join(drive, 'LOGO.SYS'), input);
        fs.copyFileSync(Driver, path.join(drive, 'W9XCORE.SYS'));
        const exec = name === 'exec';
        if (exec) {
            const child = Buffer.from([0xb8, 0, 0x4c, 0xcd, 0x21]); // DOS exit 0
            fs.mkdirSync(path.join(drive, 'WINDOWS'));
            for (const file of ['WIN.COM', 'WINDOWS/WIN.COM']) fs.writeFileSync(path.join(drive, file), child);
        }
        fs.appendFileSync(path.join(binary, 'CONFIG.NT'), '\r\ndevice=C:\\W9XCORE.SYS /ROOT=C:\\WINDOWS /LOGO=C:\\LOGO.SYS\r\n');
        await observeDos(stage, binary, log, 'LOGOTEST.COM', { args: exec ? ['exec'] : [] });
        assert.match(fs.readFileSync(path.join(log, 'observer.txt'), 'utf8'), /^exit=0x00000000\r?$/m);
        const data = fs.readFileSync(path.join(drive, 'LOGOTEST.BIN'));
        fs.writeFileSync(path.join(log, 'probe.bin'), data);
        assert.equal(data.length, 1600);
        const diag = at => Array.from({length:8}, (_,i) => data.readUInt16LE(at + i * 2));
        const before = diag(8), after = diag(792), retired = diag(1576);
        assert.deepEqual(data.subarray(0,8), data.subarray(1592,1600), 'BIOS vectors not restored');
        if (exec) {
            assert.deepEqual(before.slice(0,5), [0,1,1,1,0]);
            cases.push({name, before, vectorsRestored:true});
            return;
        }
        assert.equal(before[2], valid ? 1 : 0, 'Rendered count');
        assert.equal(before[4], valid ? 0 : 2, 'Validation result');
        assert.equal(retired[3], valid ? 1 : 0, 'Mode-change handoff');
        assert.equal(retired[6], retired[7], 'Animation continued after retirement');
        const delta = (after[6] - before[6]) & 65535;
        const a = data.subarray(24,792), b = data.subarray(808,1576);
        if (valid) {
            assert(delta >= 1 && delta < 20, 'No bounded timer animation');
            assert.deepEqual(a.subarray(0,708), b.subarray(0,708), 'Non-animation palette changed');
            const ring = a.subarray(708);
            assert.deepEqual(b.subarray(708), Buffer.concat([ring.subarray(delta*3),ring.subarray(0,delta*3)]));
        } else { assert.equal(delta,0); assert.deepEqual(a,b); }
        cases.push({name, valid, before, after, retired, animationSteps:delta, vectorsRestored:true});
    });
}
writeJson(path.join(out, 'result.json'), {passed:true, driver:hashFile(Driver), probe:hashFile(probe), cases});
console.log('PASS original artwork, live animation, invalid files and vector retirement (' + cases.length + ' DOS sessions)');
