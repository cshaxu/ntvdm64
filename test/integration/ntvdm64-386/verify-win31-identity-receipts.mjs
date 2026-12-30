import { shortPattern } from '../../support/output-path.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildOwnedPath, hashFile, writeJson } from '../../support/fixture-process.mjs';
import { readIdentityReceipt, readReuseReceipt, vmIdentitySignature, writeIdentityJson } from './vm-identity-receipts.mjs';

const roles = ['A', 'B'];

function verifyBlockedKeyboard(traceFile, consume) {
    const trace = fs.readFileSync(traceFile, 'utf8').split(/\r?\n/);
    const blocked = trace.findIndex(line => /^18 [0-9a-f]{8} [0-9a-f]{8}$/i.test(line));
    assert(blocked >= 0, 'Missing blocked keyboard event');
    const [, target, flags] = trace[blocked].split(' ');
    assert(parseInt(flags, 16) & 0x400, 'Stimulus target was not blocked');
    const stimulus = trace.findIndex((line, index) => index > blocked && /^17 \w+ 00000041$/i.test(line));
    const firstHostWake = trace.findIndex((line, index) => index > stimulus && /^19 /.test(line));
    assert(stimulus > blocked && firstHostWake > stimulus, 'Missing blocked/stimulus/wake ordering');
    const irq1BeforeHostWake = trace.slice(stimulus + 1, firstHostWake)
        .filter(line => line.toLowerCase().startsWith('1033 ' + target.toLowerCase() + ' ')).length;
    if (consume) assert.deepEqual(trace.filter(line => /^22 /.test(line)).map(line => line.toLowerCase()),
        ['22 ' + target.toLowerCase() + ' 0000001e', '22 ' + target.toLowerCase() + ' 0000009e'],
        'Exact target make/break consumption not proved');
    return { target, blocked, stimulus, firstHostWake, irq1BeforeHostWake, traceSha256: hashFile(traceFile) };
}

export function verifyWin31Identity({
    InstallRoot, OutputRoot, ChainEditors, DriverImage, Retirement, RetireCommand, InitializationFailure, Reuse, ReuseMapRoot,
    Continuation, RealCommand, DirectImageOnly, ProductionComspec, ProductionNative, GuestCodepage, GuestGridControl, GuestGridSwitch,
    Keyboard, BlockedKeyboard, ConsumeKeyboard, VideoApplication, NestedCommand, NestedMapRoot, NestedMapMissing, VisibleResizeRoundTrip,
    ReentrantCommand, NestedRedirect, DirectoryRoot, DirectoryPair, UnreadInputMode, GuestResumeOrder, NativeHostDirectoryRoot
}) {
    const install = fs.realpathSync(InstallRoot);
    const owned=ChainEditors?new RegExp(String.raw`^${shortPattern}\\[0-9a-f]\\E$`, 'i'):new RegExp(String.raw`^${shortPattern}\\[a-z0-9_.-]+$`, 'i');
    assert(owned.test(install), 'Expected an isolated Win31 guest copy');
    const task = buildOwnedPath(OutputRoot);
    const patch = name => path.join(install, 'PATCH', name);
    const runtime = name => path.join(task, 'runtime', name);
    function guestFile(name) {
        const file = patch(name);
        const data = fs.readFileSync(file);
        if (!ChainEditors) fs.copyFileSync(file, runtime(name));
        return data;
    }

    if (NativeHostDirectoryRoot) for (const role of roles) {
        const marker = path.join(NativeHostDirectoryRoot, 'V' + role, 'CWD.OK');
        const lines = fs.readFileSync(marker, 'utf8').replace(/\r?\n$/, '').split(/\r?\n/);
        assert(lines.length === 3 && lines[0] === role && lines[2] === 'DIRECTORY-ID-OK', 'Native mapped cwd mismatch: ' + role);
        fs.copyFileSync(marker, runtime('CWD-' + role + '.OK'));
    }
    if (GuestResumeOrder) for (const role of roles) {
        const ack = guestFile('ACK-' + role + '.OK');
        assert(ack.length === 1 && ack[0] === role.charCodeAt(0), 'Guest resume acknowledgment failed: ' + role);
    }

    const api = guestFile('VMLOAD.BIN');
    assert(api.length >= 12, 'Truncated guest API result');
    const result = { api: api.readUInt32LE(0), signature: api.readUInt32LE(4), vm: api.readUInt32LE(8),
        driver: hashFile(ChainEditors?DriverImage:patch('MLTITASK.386')) };
    if (!ChainEditors) writeJson(runtime('vxd-result.json'), result);
    if (InitializationFailure) {
        const rollback = fs.readFileSync(path.join(task, 'initialization-rollback.bin'));
        assert(rollback.length === 4 && rollback.readUInt32LE() === 1 && result.signature !== vmIdentitySignature,
            'Initialization failure and actual IRQ rollback not proved');
        console.log('PASS injected initialization failure and actual guest IRQ rollback');
        return;
    }
    assert(result.signature === vmIdentitySignature && result.vm, 'VxD API identity did not pass');

    function verifyReuse(rows) {
        const row = readReuseReceipt(guestFile('REUSE.BIN'), rows, Boolean(ReuseMapRoot));
        writeIdentityJson(runtime('vm-reuse.json'), row);
        if (ReuseMapRoot) {
            const marker = path.join(ReuseMapRoot, 'REUSE.OK');
            assert.equal(fs.readFileSync(marker, 'utf8'), 'REUSE-MAP', 'Reused VM mapped read/write failed');
            fs.copyFileSync(marker, runtime('REUSE.OK'));
        }
        console.log('PASS reused VMM handle, stale wake rejection and counted completion');
        if (RetireCommand) console.log('PASS reused VM executes a new native command and receives exit code 37');
    }
    if (Retirement) {
        const rows = roles.map(name => {
            const data = guestFile(name + '.BIN');
            assert(data.length === 28 && data.toString('ascii', 0, 4) === 'VRET', 'Invalid retirement witness: ' + name);
            return { name, vm: data.readUInt32LE(4), generation: data.readBigUInt64LE(8),
                error: data.readUInt32LE(16), blocked: data.readUInt32LE(20), rejected: data.readUInt32LE(24) };
        });
        writeIdentityJson(runtime('vm-retirement.json'), rows);
        const [a, b] = rows;
        assert(!a.error && !b.error && a.vm && b.vm && a.vm !== b.vm && b.blocked === 0x400 && b.rejected === 1,
            'Forced retirement or stale wake failed');
        if (RetireCommand) {
            assert.equal(guestFile('NATIVE.OK').toString('utf8').trim(), 'READY', 'Native command start before retirement not proved');
            console.log('PASS native command started before forced VM retirement');
        }
        console.log('PASS forced retirement of blocked VM and rejected late wake');
        if (Reuse) verifyReuse(rows);
        return;
    }

    const bytes = (DirectoryPair ? 137 : Continuation ? 76 : 72) + (GuestCodepage ? 8 : 0) + (GuestGridControl ? 16 : 0) +
        (GuestGridSwitch ? 2 : 0) + (UnreadInputMode ? 8 : 0) + (VideoApplication ? 10 : 0) + (Keyboard ? 2 : 0) +
        (VisibleResizeRoundTrip ? 24 : 0);
    const rows = roles.map(name => {
        const data = guestFile(name + '.BIN');
        const row = readIdentityReceipt(data, name, bytes, DirectoryPair || (VisibleResizeRoundTrip && ProductionNative));
        if (DirectoryPair) {
            const end = data.indexOf(0, 72);
            assert(end > 72, 'Missing DOS directory for VM ' + name);
            row.directory = data.toString('latin1', 72, end);
            assert.equal(row.directory.toUpperCase(), path.join(DirectoryRoot, 'V' + name).slice(3).toUpperCase(),
                'Wrong directory after peer CD in VM ' + name);
            row.relativeOwner = String.fromCharCode(data[136]);
            assert.equal(row.relativeOwner, name, 'Drive-relative open read the peer file');
        }
        const u16 = offset => data.readUInt16LE(offset);
        const words = count => Array.from({ length: count }, (_, index) => u16(76 + 2 * index));
        if (Continuation) {
            if (GuestCodepage) console.log(name + ' codepage stage/actual/result/cell=' + words(4).join(','));
            if (VideoApplication) console.log(name + ' VIDEO stage/samples/height/offset=' + words(5).join(','));
            if (UnreadInputMode) console.log(name + ' unread stage/index/actual/expected=' + words(4).join(','));
            row.continuationCount = u16(72);
            row.continuationErrors = u16(74);
            if (VisibleResizeRoundTrip) {
                row.grids = [76, 84, 92].map(i => ({ columns: data[i], page: data[i+1], cursor: u16(i+2),
                    rows: data[i+4]+1, height: u16(i+6) }));
                console.log(name, row.grids, row.continuationCount, row.continuationErrors);
                assert.deepEqual(row.grids.map(g => [g.columns, g.rows, g.height, g.page]),
                    [[80, 25, 16, 0], [80, 50, 8, 0], [80, 25, 16, 0]], 'Guest BIOS round trip ' + name);
                assert.deepEqual(row.grids.slice(1).map(g => g.cursor), [0x1901, 0x0c01], 'Guest cursor ' + name);
            }
            if (GuestGridControl) {
                console.log(name + ' grid stage=' + u16(76) + ' return=' + data.readUInt32LE(78).toString(16) +
                    ' row=' + u16(82) + ' height=' + u16(84));
                if (GuestGridSwitch) {
                    row.gridConfigurations = u16(92);
                    assert.equal(row.gridConfigurations, 3, 'Guest grid transitions incomplete: ' + name);
                }
                row.fontNonzeroBytes = u16(86);
                row.fontPreservationChecks = u16(88);
                row.palettePreservationChecks = u16(90);
                assert.equal(row.palettePreservationChecks, 3, 'Guest palette preservation not proved: ' + name);
                assert(row.fontNonzeroBytes && row.fontPreservationChecks === 3, 'Nonempty glyph preservation not proved: ' + name);
            }
            const expected = DirectImageOnly || ProductionComspec ? 1 : ProductionNative ? 2 : 3;
            assert(row.continuationCount === expected && !row.continuationErrors, 'Detached BOP continuation state failed: ' + name);
        }
        if (Keyboard) {
            row.keyboard = u16(bytes - 2);
            assert.equal(row.keyboard, name === 'A' ? ConsumeKeyboard ? 0 : 0x1e61 : 0x3062, 'Guest keyboard calibration failed: ' + name);
        }
        return row;
    });
    if (!ChainEditors) writeIdentityJson(runtime('vm-pair.json'), rows);
    if (BlockedKeyboard) writeJson(runtime('blocked-keyboard.json'),
        verifyBlockedKeyboard(path.join(task, 'continuation-trace.txt'), ConsumeKeyboard));

    // The peer receipt, not the diagnostic clock samples, proves overlap.
    assert(rows[0].vm !== rows[1].vm && rows[0].generation !== rows[1].generation, 'Distinct live VM identities not proved');
    console.log('PASS two concurrent DOS VMs, negative API and 320 callback checks');

    if (NestedCommand) for (const role of roles) {
        const cells = guestFile(role + '.TXT');
        assert.equal(cells.length, 4000, 'Nested text extent mismatch');
        const chars = Buffer.alloc(2000);
        for (let i = 0; i < chars.length; ++i) chars[i] = cells[2 * i];
        const screen = chars.toString('ascii');
        fs.writeFileSync(runtime(role + '.text.txt'), screen);
        if (ReentrantCommand) assert(screen.includes('command /c cmd /c mem'), 'Missing reentrant command: ' + role);
        if (NestedMapRoot) {
            const nativeResult = NestedMapMissing ? 51 : role === 'A' ? 37 : 38;
            assert(screen.includes('NESTED-RC=' + nativeResult), 'Inner mapped exit not returned: ' + role);
            const witness = 'NESTED-MAP-' + role;
            const marker = path.join(NestedMapRoot, 'NEST' + role + '.OK');
            if (NestedMapMissing) assert(!screen.includes(witness) && !fs.existsSync(marker), 'Missing input produced a false success');
            else {
                assert(screen.includes(witness) && fs.readFileSync(marker, 'utf8') === witness + '\r\n', 'Inner mapped output mismatch: ' + role);
                fs.copyFileSync(marker, runtime('NEST' + role + '.OK'));
            }
        } else if (NestedRedirect) {
            const redirect = path.join(DirectoryRoot, 'V' + role, 'result.txt');
            const text = fs.readFileSync(redirect, 'utf8');
            fs.copyFileSync(redirect, runtime(role + '.redirect.txt'));
            assert(/bytes total conventional memory/i.test(text) && /largest executable program size/i.test(text) &&
                new RegExp('^' + role + '\\s*$', 'im').test(text), 'Invalid nested redirect or append: ' + role);
            assert(/bytes total conventional memory/i.test(screen), 'Missing nested pipe output: ' + role);
        } else {
            assert(/bytes total conventional memory/i.test(screen) && /largest executable program size/i.test(screen), 'Missing real MEM output: ' + role);
        }
    }
    if (NestedCommand) console.log(NestedMapMissing ? 'PASS missing inner DOS input returns 51 without false success' :
        NestedMapRoot ? 'PASS inner mapped DOS read/write and distinct exit codes' : 'PASS both guest VMs received actual nested MEM output');
    if (UnreadInputMode) for (const role of roles) for (const round of ['0', '1']) {
        const first = guestFile('INPUT-' + role + '-' + round + '.txt').toString('utf8').split(/\r?\n/, 1)[0];
        const count = UnreadInputMode === 'sequence' ? 40 : 2;
        assert.match(first, new RegExp('synthetic-unread=' + UnreadInputMode + ' .*requested=' + count +
            ' written=' + count + ' .*error=0$', 'i'), 'Native unread records not proved: ' + role + '/' + round);
    }
    if (UnreadInputMode) console.log('PASS native unread input through guest BIOS in both VMs and command rounds');
    if (ProductionComspec) console.log('PASS production 54:0A with test COMSPEC in both DOS VMs');
    else if (DirectImageOnly) console.log('PASS production direct 54:08 AH=0 in both DOS VMs');
    else if (ProductionNative) console.log('PASS production 54:08 AH=0/AH=1 in both DOS VMs');
    else if (RealCommand) console.log('PASS native 54:08 AH=0/AH=1 and 54:0A with provider stimulus in both DOS VMs');
    else if (Continuation) console.log('PASS diagnostic 54:08 AH=0/AH=1 and 54:0A in both DOS VMs');
    if (Reuse) verifyReuse(rows);
}
