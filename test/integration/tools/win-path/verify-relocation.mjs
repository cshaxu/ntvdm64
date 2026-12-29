import assert from 'node:assert/strict';
import { spawnSync } from '../../../support/integration-process.mjs';
import fs from 'node:fs';
import path from 'node:path';
import { scratchDirectory, shortScratch, cmdLine, fixtureOptions, freshEvidence, hashFile, repo } from '../../../support/fixture-process.mjs';
import { shellLinkFields, shellLinkPrefix } from '../../../support/addon-format-evidence.mjs';

const [mode, ...arguments_] = process.argv.slice(2);
const cases = new Map([
    ['link', { run: links, required: [] }],
    ['links9x', { run: links9x, required: ['Win95', 'Win98', 'WinMe'] }],
    ['ini', { run: iniFiles, required: ['Grp'], optional: ['Version'] }],
    ['win30', { run: win30, required: ['Source'] }],
    ['multisz', { run: multisz, required: ['System'] }],
    ['registry', { run: shccRegistry, required: ['Regdat'] }],
    ['packages', { run: packages, required: ['Win31Fixture', 'Win95Source'], optional: ['Win30Fixture'] }]
]);
const spec = cases.get(mode);
assert(spec, 'Expected ' + [...cases.keys()].join(', '));
const options = fixtureOptions(['Bin', 'Out', ...spec.required], spec.optional, arguments_);
const binaries = fs.realpathSync(options.Bin);
const out = freshEvidence('Out', ['--out', options.Out]);
const at = name => path.join(out, name);
const read = file => fs.readFileSync(file);

function execute(image, args, { succeeds = true, exit, ...settings } = {}) {
    const result = spawnSync(image, args.map(String), { timeout: 60000, ...settings });
    if (result.error) throw result.error;
    assert(Number.isInteger(result.status) && result.status >= 0 && result.status <= 255,
        'Command did not exit normally: ' + image + ' (' + result.status + ')');
    const diagnostic = [image, ...args, result.status, result.stdout, result.stderr].join(' ');
    if (exit !== undefined) assert.equal(result.status, exit, diagnostic);
    else assert.equal(result.status === 0, succeeds, diagnostic);
    return result.stdout;
}

function tool(name, ...args) {
    return execute(path.join(binaries, name + '.exe'), args);
}

function snapshot(root) {
    const files = fs.readdirSync(root, { recursive: true, withFileTypes: true });
    return Object.fromEntries(files.filter(entry => entry.isFile()).map(entry => {
        const file = path.join(entry.parentPath, entry.name);
        return [path.relative(root, file), hashFile(file)];
    }));
}


function links() {
    const target = at('TEST.LNK');
    tool('lnk', 'create', target, '--target', 'C:\\OTHER\\APP.EXE', '--directory', 'C:\\OLD\\DIR',
        '--icon', 'C:\\OLDish\\ICON.ICO', '--description', 'preserve', '--arguments', 'argument');
    const before = read(target);
    tool('winpath', 'relocate-file', target, 'C:\\OLD', 'D:\\NEW');
    const shown = tool('lnk', 'show', target).toString('utf8').split(/\r?\n/);
    for (const field of ['TARGET=C:\\OTHER\\APP.EXE', 'DIRECTORY=D:\\NEW\\DIR',
        'ICON=C:\\OLDish\\ICON.ICO', 'DESCRIPTION=preserve', 'ARGUMENTS=argument']) assert(shown.includes(field), field);
    assert.deepEqual(shellLinkPrefix(read(target)), shellLinkPrefix(before));
    const after = read(target);
    tool('winpath', 'relocate-file', target, 'Z:\\NOTFOUND', 'D:\\NEW');
    assert.deepEqual(read(target), after);

    const accent = at('ACCENT.LNK');
    tool('lnk', 'create', accent, '--target', 'C:\\OTHER\\APP.EXE', '--directory', 'C:\\ÄLD\\DIR');
    tool('winpath', 'relocate-file', accent, 'C:\\äld', 'D:\\NEW');
    assert(tool('lnk', 'show', accent).toString('utf8').split(/\r?\n/).includes('DIRECTORY=D:\\NEW\\DIR'));
    console.log('PASS LNK independent fields, Unicode case, prefix boundary, target structure and no-op identity');
}


function links9x() {
    const show = file => shellLinkFields(tool('lnk', 'show', file, '--codepage', '936'));
    const originals = [];
    for (const system of ['Win95', 'Win98', 'WinMe']) {
        const inputs = fs.readdirSync(options[system], { recursive: true, withFileTypes: true })
            .filter(entry => entry.isFile() && /\.lnk$/i.test(entry.name))
            .map(entry => path.join(entry.parentPath, entry.name)).sort();
        assert(inputs.length, 'Missing original shortcuts for ' + system);
        for (const source of inputs) {
            const copy = at('original-' + originals.length + '.lnk');
            const sha256 = hashFile(source);
            fs.copyFileSync(source, copy, fs.constants.COPYFILE_EXCL);
            const { TARGET, WRITABLE } = show(copy);
            const update = target => ['update', copy, '--target', target, '--codepage', '936'];
            // Preserve the 95 drive relocation. Later releases include long
            // names, so supply an explicit DOS destination for the classic PIDL.
            const destination = system === 'Win95' ? TARGET.replace('C:\\', 'O:\\') : 'O:\\WINDOWS\\APP.EXE';
            if (WRITABLE === '0') {
                execute(path.join(binaries, 'lnk.exe'), update(destination), { exit: 1 });
                assert.equal(hashFile(copy), sha256);
            } else {
                assert.equal(WRITABLE, '1');
                tool('lnk', ...update(destination));
                const fields = show(copy);
                assert.equal(fields.TARGET, destination);
                assert.equal(fields.PIDL, '1');
            }
            assert.equal(hashFile(source), sha256, 'Original link changed: ' + source);
            originals.push({ system, source, sha256, writable: WRITABLE === '1' });
        }
        console.log('PASS ' + system + ' shortcuts: ' + inputs.length);
    }
    const distinct = new Set(originals.map(item => item.sha256)).size;
    assert(distinct >= 20, 'Expected at least 20 distinct original Win9x shortcuts');
    assert(new Set(originals.filter(link => link.writable).map(link => link.sha256)).size >= 20);
    fs.writeFileSync(at('result.json'), JSON.stringify({ passed: true, distinct, originals }) + '\n');
}

function iniFiles() {
    const root = scratchDirectory('reloc', shortScratch);
    try {
        relocateIniFiles(root);
        fs.writeFileSync(at('result.json'), JSON.stringify({ version: options.Version ?? '31', passed: true }) + '\n', { flag: 'wx' });
    } finally {
        assert.equal(fs.realpathSync(root), root, 'Relocation scratch path changed');
        fs.rmSync(root, { recursive: true });
    }
}

function relocateIniFiles(out) {
    // The old PIF fields cannot store arbitrary paths under the evidence directory.
    const at = name => path.join(out, name);
    const version = options.Version ?? '31';
    assert(['30', '31', '32'].includes(version), 'Expected a supported 3.x version');
    const sources = new Map([
        ['PROGMAN.INI', Buffer.from('[Groups]\r\nGroup1=C:\\OLD\\marker.bin\r\n')],
        ['SYSTEM.INI', Buffer.from('; keep C:\\OLD\\comment !%&\r\n[s]\n  file = "C:\\OLD\\program.exe"  ; keep C:\\OLD\\comment\n' +
            'file=C:\\OLDish\\unchanged\n;file=C:\\OLD\\disabled.exe\nend=no-newline')],
        ['marker.bin', Buffer.from('not a group or executable')]
    ]);
    for (const [name, data] of sources) fs.writeFileSync(at(name), data);
    tool('pif', 'create', at('TEST.PIF'), '--title', 'Test', '--program', 'C:\\OLD\\TEST.EXE', '--directory', 'C:\\OLD',
        '--arguments', '', '--config', 'C:\\OLD\\CONFIG.NT', '--autoexec', 'C:\\OLD\\AUTOEXEC.NT');
    fs.copyFileSync(options.Grp, at('MAIN.GRP'));
    tool('grp', 'set', at('MAIN.GRP'), 1, 'program', '"C:\\OLD\\CONTROL.EXE" /x C:\\OLDish');
    sources.set('TEST.PIF', read(at('TEST.PIF')));
    sources.set('MAIN.GRP', read(at('MAIN.GRP')));

    const input = at('source.bin'), output = at('replacement.bin');
    const prefix = Buffer.from('C:\\OLD\r\n');
    const replaceText = ['replace-text', input, output, 'C:\\OLD', 'C:\\NEW'];
    fs.writeFileSync(input, prefix);
    tool('winpath', ...replaceText);
    assert.deepEqual(read(output), Buffer.from('C:\\NEW\r\n'));
    fs.unlinkSync(output);
    const preserved = Buffer.from('preserve existing output');
    const winpath = path.join(binaries, 'winpath.exe');
    fs.unlinkSync(input);
    execute(winpath, replaceText, { exit: 1 });
    assert(!fs.existsSync(output));
    fs.writeFileSync(output, preserved);
    execute(winpath, replaceText, { exit: 1 });
    assert.deepEqual(read(output), preserved);
    fs.unlinkSync(output);

    tool('winpath', 'apply', version, out, '--codepage', 1252);
    assert.equal(read(at('PROGMAN.INI')).toString(), sources.get('PROGMAN.INI').toString().replace('C:\\OLD', () => out));
    const system = sources.get('SYSTEM.INI').toString().replace('"C:\\OLD\\program.exe"', () => '"' + out + '\\program.exe"')
        .replace(';file=C:\\OLD\\disabled.exe', () => ';file=' + out + '\\disabled.exe');
    assert.equal(read(at('SYSTEM.INI')).toString(), system);
    assert.equal(tool('grp', 'get', at('MAIN.GRP'), 1, 'program').toString().trim(), '"' + out + '\\CONTROL.EXE" /x C:\\OLDish');
    const pif = tool('pif', 'show', at('TEST.PIF')).toString().split(/\r?\n/);
    assert(pif.includes('PROGRAM=' + out + '\\TEST.EXE') && pif.includes('CONFIG=' + out + '\\CONFIG.NT'));

    const journal = at('.WINPATH/JOURNAL');
    const live = Object.fromEntries([...sources.keys()].map(name => [name, hashFile(at(name))]));
    const saved = read(journal);
    fs.writeFileSync(journal, saved.subarray(0, -1));
    execute(winpath, ['undo', version, out], { exit: 1 });
    for (const [name, hash] of Object.entries(live)) assert.equal(hashFile(at(name)), hash);
    fs.writeFileSync(journal, saved);
    tool('winpath', 'undo', version, out, '--codepage', 1252);
    for (const [name, data] of sources) assert.deepEqual(read(at(name)), data);
    assert(!fs.existsSync(at('.WINPATH')));
    console.log('PASS WINPATH ' + version + ' INI occurrences, comments, mixed endings, link fields and exact undo');
    console.log('PASS missing input and truncated journal rejection, existing-output and input preservation');
}

function win30() {
    fs.cpSync(fs.realpathSync(options.Source), out, { recursive: true });
    const before = snapshot(out);
    tool('winpath', 'apply', '30', out, '--codepage', 1252);
    assert(fs.statSync(at('.WINPATH/JOURNAL')).isFile());
    assert(read(at('PROGMAN.INI')).includes(Buffer.from(out, 'ascii')));
    tool('winpath', 'undo', '30', out);
    assert.deepEqual(snapshot(out), before);
    assert(!fs.existsSync(at('.WINPATH')));
    console.log('PASS copied Windows 3.0 installation apply and exact undo');
}

function readRegistryRows(reg, hive, limit, onePage = false, options = []) {
    const rows = [];
    let cursor = 0;
    for (;;) {
        const page = execute(reg, ['list', hive, cursor, limit, ...options]).toString('ascii').trimEnd().split(/\r?\n/);
        assert(page.shift().startsWith('HIVE\t'), 'Missing registry identity');
        const [marker, next] = page.pop().split('\t');
        assert.equal(marker, 'NEXT');
        rows.push(...page.map(line => {
            const row = line.split('\t');
            assert.equal(row[0], 'ROW');
            assert.equal(row.length, 6);
            return row;
        }));
        if (onePage || next === 'END') return rows;
        const following = Number(next);
        assert(following === cursor + page.length && following > cursor, 'Registry pagination did not advance');
        cursor = following;
    }
}

function systemRoot(rows) {
    const row = rows.find(row => Buffer.from(row[3], 'hex').toString('latin1').toLowerCase() ===
        'software\\microsoft\\windows\\currentversion' && Buffer.from(row[4], 'hex').toString('latin1').toLowerCase() === 'systemroot');
    assert(row, 'Missing Win95 SystemRoot');
    return Buffer.from(row[5], 'hex').toString('latin1').replace(/\0+$/, '');
}

function multisz() {
    const system = options.System;
    const reg = path.join(binaries, 'reg.exe');
    const rows = readRegistryRows(reg, system, 3, true);
    assert.equal(rows.length, 3);
    const values = [[7, 'O:\\OLD\\one\0O:\\OLD\\two\0\0'], [2, 'O:\\OLD\\three\0'], [3, 'O:\\OLD\\opaque\0']];
    const script = at('create.tsv');
    const lines = rows.map((row, i) => ['SET', row[1], row[2], values[i][0], row[5],
        Buffer.from(values[i][1], 'ascii').toString('hex')].join('\t'));
    fs.writeFileSync(script, ['HIVE\t' + hashFile(system).toLowerCase(), ...lines].join('\n') + '\n', 'ascii');
    const hive = at('fixture.dat'), migrated = at('migrated.dat');
    tool('reg', 'batch', system, hive, script);
    tool('winpath', 'replace-equal', hive, migrated, 'O:\\OLD', 'Q:\\NEW');
    const actual = readRegistryRows(reg, migrated, 3, true);
    assert.deepEqual(actual.map(row => Number(row[2])), [7, 2, 3]);
    assert.deepEqual(actual.map(row => Buffer.from(row[5], 'hex').toString('latin1')),
        ['Q:\\NEW\\one\0Q:\\NEW\\two\0\0', 'Q:\\NEW\\three\0', 'O:\\OLD\\opaque\0']);
    console.log('PASS WINPATH REG_MULTI_SZ and REG_EXPAND_SZ paths; binary data remains opaque');

    const rootHive = at('SYSTEM.DAT');
    fs.copyFileSync(system, rootHive);
    const before = hashFile(rootHive);
    const expected = systemRoot(readRegistryRows(reg, rootHive, 256));
    assert.equal(tool('winpath', 'discover', '95', out).toString('latin1').trimEnd(), 'OLD_ROOT=' + expected);
    assert.equal(hashFile(rootHive), before);
    execute(path.join(binaries, 'winpath.exe'), ['discover', '95', at('absent')], { succeeds: false });
    console.log('PASS Win95 registered-root discovery is read-only and rejects a missing hive');
}

function shccRegistry() {
    const reg = path.join(binaries, 'reg.exe');
    const source = path.resolve(options.Regdat);
    const samples = new Map();
    for (const version of ['30', '31', '32', 'cp932', 'cp936']) {
        const dbcs = version.startsWith('cp');
        const codepage = dbcs ? Number(version.slice(2)) : 1252;
        const args = ['--codepage', codepage];
        const mode = dbcs ? (codepage === 932 ? '31' : '32') : version;
        const root = at(dbcs ? version : 'w' + version);
        const file = name => path.join(root, name);
        const hive = file('REG.DAT'), changes = file('changes.txt');
        const seed = Buffer.concat([Buffer.from('C:\\'), codepage === 932 ? Buffer.from('8141', 'hex') :
            codepage === 936 ? Buffer.from('d6d0cec4', 'hex') : Buffer.from('OLD')]);
        const marker = codepage === 932 ? Buffer.from('815c', 'hex') : Buffer.from('marker');
        const markerName = (codepage === 932 ? new TextDecoder('shift_jis').decode(marker) : marker.toString()) + '.bin';
        fs.mkdirSync(root);
        fs.writeFileSync(file(markerName), 'marker');
        fs.writeFileSync(file('PROGMAN.INI'), Buffer.concat([Buffer.from('[Groups]\r\nGroup1='), seed,
            Buffer.from('\\'), marker, Buffer.from('.bin\r\n')]));
        if (codepage === 1252) fs.writeFileSync(file('SYSTEM.INI'), '[boot]\r\nshell=C:\\OLD\\TEST.EXE\r\n');
        if (codepage === 936) {
            const old = tool('winpath', 'discover', '32', root, ...args);
            assert.deepEqual(old.toString('latin1').trimEnd(), 'OLD_ROOT=' + seed.toString('latin1'));
        }

        // Only the input sample is shared. Check every row of each migrated hive below.
        if (!samples.has(codepage))
            samples.set(codepage, readRegistryRows(reg, source, codepage === 932 ? 2 : 1, true, args));
        const selected = samples.get(codepage);
        assert.equal(selected.length, codepage === 932 ? 2 : 1, 'Missing source values');
        const suffix = dbcs ? '\\RUN.EXE' : '\\PROGRAM.EXE /x';
        const values = [Buffer.concat([seed, Buffer.from(suffix)])];
        if (codepage === 932) values.push(Buffer.concat([Buffer.from('C:\\'), Buffer.from('8161', 'hex'), Buffer.from('\\KEEP.EXE')]));
        const lines = selected.map((row, i) => ['SET', row[1], row[2], row[2], row[5], values[i].toString('hex')].join('\t'));
        fs.writeFileSync(changes, ['HIVE\t' + hashFile(source).toLowerCase(), ...lines].join('\n') + '\n', 'ascii');
        tool('reg', 'batch', source, hive, changes, ...args);
        fs.unlinkSync(changes);
        const before = snapshot(root);
        tool('winpath', 'apply', mode, root, ...args);
        const updated = readRegistryRows(reg, hive, 256, false, args);
        selected.forEach((row, i) => {
            const matches = updated.filter(item => item[3] === row[3] && item[4] === row[4]);
            assert.equal(matches.length, 1);
            assert.deepEqual(Buffer.from(matches[0][5], 'hex'), i ? values[i] : Buffer.from(root + suffix, 'ascii'));
        });
        if (version === '30') {
            execute(path.join(binaries, 'winpath.exe'), ['undo', '31', root], { succeeds: false });
            assert(fs.statSync(file('.WINPATH/JOURNAL')).isFile());
        }
        tool('winpath', 'undo', mode, root);
        assert.deepEqual(snapshot(root), before);
        assert(!fs.existsSync(file('.WINPATH')));
        console.log('PASS WINPATH ' + version + ' SHCC relocation and exact undo');
    }
}

function packages() {
    for (const version of ['30', '31', '32', '95']) {
        const packageHome = at('package' + version);
        const packageDir = path.join(packageHome, 'tools/win-path');
        const release = path.join(packageHome, 'assets/release');
        fs.mkdirSync(packageDir, { recursive: true });
        fs.mkdirSync(release, { recursive: true });
        for (const name of ['APPLY.CMD', 'UNAPPLY.CMD']) fs.copyFileSync(path.join(repo, 'tools/win-path', name), path.join(packageDir, name));
        for (const name of ['winpath', 'ini', 'pif', 'grp', 'lnk', 'reg'])
            fs.copyFileSync(path.join(binaries, name + '.exe'), path.join(release, name + '.exe'));

        const root = at('w' + version);
        const file = name => path.join(root, name);
        const reg = path.join(release, 'reg.exe');
        const journal = file('.WINPATH/JOURNAL');
        let originalRoot, userValue;
        if (version === '95') {
            fs.mkdirSync(root);
            for (const name of ['SYSTEM.DAT', 'USER.DAT']) fs.copyFileSync(path.join(options.Win95Source, name), file(name));
            originalRoot = systemRoot(readRegistryRows(reg, file('SYSTEM.DAT'), 128));
            fs.writeFileSync(file('SYSTEM.INI'), '[boot]\r\nshell=' + originalRoot + '\\EXPLORER.EXE\r\n', 'latin1');
            userValue = readRegistryRows(reg, file('USER.DAT'), 128).find(row => row[2] === '1' &&
                Buffer.from(row[5], 'hex').toString('latin1').toLowerCase().startsWith(originalRoot.toLowerCase() + '\\'));
            assert(userValue, 'Missing relocatable user value');
        } else {
            const source = version === '30' && options.Win30Fixture ? options.Win30Fixture : options.Win31Fixture;
            fs.cpSync(fs.realpathSync(source), root, { recursive: true });
        }

        const before = snapshot(root);
        const run = (name, args, settings) => execute(process.env.ComSpec || 'cmd.exe',
            ['/d', '/v:off', '/s', '/c', cmdLine(path.join(packageDir, name + '.CMD'), args)],
            { windowsVerbatimArguments: true, ...settings });
        run('APPLY', ['98', root], { succeeds: false });
        run('APPLY', [version, root, '1252', 'extra'], { succeeds: false });
        if (version === '30') run('APPLY', [version], { input: root + '\r\n' });
        else run('APPLY', [version, root, '1252']);
        assert(fs.statSync(journal).isFile());
        run('UNAPPLY', [version === '31' ? '30' : '31', root], { succeeds: false });
        assert(fs.statSync(journal).isFile());
        if (version === '95') {
            assert.equal(systemRoot(readRegistryRows(reg, file('SYSTEM.DAT'), 128)), root);
            const matches = readRegistryRows(reg, file('USER.DAT'), 128).filter(row =>
                row[2] === userValue[2] && row[3] === userValue[3] && row[4] === userValue[4]);
            assert.equal(matches.length, 1);
            assert.equal(Buffer.from(matches[0][5], 'hex').toString('latin1'),
                root + Buffer.from(userValue[5], 'hex').toString('latin1').slice(originalRoot.length));
        }
        run('APPLY', [version, root], { succeeds: false });

        const system = file('SYSTEM.INI');
        const installed = read(system);
        assert.notEqual(hashFile(system), before['SYSTEM.INI'], 'SYSTEM.INI must be in the migration journal');
        const edited = Buffer.concat([installed, Buffer.from('\r\n; user edit\r\n')]);
        fs.writeFileSync(system, edited);
        run('UNAPPLY', [version, root], { succeeds: false });
        assert.deepEqual(read(system), edited);
        assert(fs.statSync(journal).isFile());
        fs.writeFileSync(system, installed);
        run('UNAPPLY', [version, root]);
        assert.deepEqual(snapshot(root), before);
        assert(!fs.existsSync(file('.WINPATH')));
        console.log('PASS Win' + version + ' CMD apply, repeat rejection, changed-file refusal and exact undo');
    }
}

spec.run();
