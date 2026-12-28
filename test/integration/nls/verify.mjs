import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import {stageDos,observeDos} from '../private-drives/observe-private-dos.mjs';
import { packageComponents } from '../../support/package-manifest.mjs';
import {fixtureOptions,freshEvidence,repo,runOwned,hashFile,writeJson} from '../../support/fixture-process.mjs';
const {PackageRoot, OutputRoot, Query} = fixtureOptions(['PackageRoot','OutputRoot'],['Query']);
const out=freshEvidence('OutputRoot',['--output-root',OutputRoot]);
const setter=path.join(out,'NLSSET.COM');
fs.copyFileSync(path.join(repo,'assets/release/NLSSET.COM'),setter);
const query=path.join(out,'QUERY.COM');
if(Query)fs.copyFileSync(Query,query,fs.constants.COPYFILE_EXCL);
else {
 const assembled=await runOwned('nasm',['-f','bin',path.join(repo,'test/integration/nls/query.asm'),'-o',query],{timeout:10000,stdout:path.join(out,'assemble.log')});
 assert.equal(assembled.exit,0);
}
const profiles = {
    normal: [
        ['country', '999 936', 1],
        ['codepage', '86 9999', 1],
        ['overflow', '65536 936', 64],
        ['extra', '86 936 C:\\QUERY.COM', 64],
        ['cn', '86 936', 0, 86, 936],
        ['us', '1 437', 0, 1, 437]
    ],
    dosonly: [['de', '49 850', 0, 49, 850]],
    missing: [['provider', '86 936', 1]]
};

// A failed setter must bypass QUERY. Stop before another case can mask its result.
function batch(cases) {
    const lines = ['@echo off'];
    for (const [name, args, code] of cases) {
        lines.push('C:\\NLSSET.COM ' + args, 'if errorlevel ' + (code + 1) + ' goto end');
        if (code) lines.push('if errorlevel ' + code + ' goto ' + name, 'C:\\QUERY.COM', 'goto end', ':' + name);
        else lines.push('C:\\QUERY.COM', 'if errorlevel 1 goto end', 'ren C:\\NLS.BIN ' + name + '.BIN');
        lines.push('echo ' + name + '>>C:\\CASES.TXT');
    }
    return [...lines, ':end', ''].join('\r\n');
}

const hostImages = new Set(packageComponents.map(name => name.toLowerCase()));
const results = [];
for (const [profile, cases] of Object.entries(profiles)) {
    const log = path.join(out, profile);
    fs.mkdirSync(log);
    await stageDos(PackageRoot, [path.join(PackageRoot, 'SYSTEM32/COMMAND.COM')], async (stage, binary) => {
        const c = path.join(stage, 'drivec'), mirror = path.join(stage, 'driveroot'), empty = path.join(stage, 'empty');
        fs.mkdirSync(c);
        fs.mkdirSync(empty);
        const back = path.join(mirror, stage.slice(3));
        fs.mkdirSync(back, {recursive:true});
        fs.copyFileSync(setter, path.join(c, 'NLSSET.COM'));
        fs.copyFileSync(query, path.join(c, 'QUERY.COM'));
        const provider = profile !== 'missing';
        if (provider) fs.appendFileSync(path.join(binary, 'AUTOEXEC.NT'),
            '\r\n%SystemRoot%\\system32\\NLSFUNC.EXE %SystemRoot%\\system32\\COUNTRY.SYS\r\n');
        if (profile === 'dosonly') fs.appendFileSync(path.join(binary, 'CONFIG.NT'), '\r\ndosonly\r\n');
        fs.writeFileSync(c + '/RUN.BAT', batch(cases));
        for (const n of ['SYSTEM','SYSTEM32','SYSTEM.INI','tests'])
            if (fs.existsSync(stage + '/' + n)) fs.cpSync(stage + '/' + n, back + '/' + n, {
                recursive: true, filter: file => n !== 'SYSTEM32' || !hostImages.has(path.basename(file).toLowerCase())
            });
        const drives = [...'ABCDEFGHIJKLMNOPQRSTUVWXYZ'].map(n =>
            n + '=' + path.win32.normalize(n === 'C' ? c : n === stage[0].toUpperCase() ? mirror : empty));
        fs.writeFileSync(stage + '/ntvdm64.ini', ['[Drives]', ...drives, ''].join('\r\n'));
        await observeDos(stage, binary, log, 'COMMAND.COM', {args:['/c','C:\\RUN.BAT'], forceDos:false});
        const completed = fs.readFileSync(c + '/CASES.TXT', 'ascii').trim().split(/\s+/);
        assert.deepEqual(completed, cases.map(([name]) => name));
        assert(!fs.existsSync(c + '/NLS.BIN'), 'Failure continued into successor');
        if (!provider) assert.match(fs.readFileSync(log + '/observer.txt', 'utf8'), /exit=0x00000001/);
        for (const [name, , code, country = 0, cp = 0] of cases) {
            if (country) {
                const data = fs.readFileSync(path.join(c, name + '.BIN'));
                fs.writeFileSync(path.join(log, name + '.BIN'), data);
                assert.equal(data.readUInt16LE(2), country);
                assert.equal(data.readUInt16LE(8), cp);
                assert.equal(data.readUInt16LE(10), 437, 'Original system codepage must remain unchanged');
                assert.equal(data.readUInt16LE(18), cp === 936 ? 0xfea1 : 0);
            }
            results.push({ name, passed:true, provider, country, cp, code });
        }
    });
}
writeJson(out + '/result.json', {passed:true, setterSha256:hashFile(setter), cases:results});
console.log('PASS NLS country/codepage, DBCS and failure gating');
