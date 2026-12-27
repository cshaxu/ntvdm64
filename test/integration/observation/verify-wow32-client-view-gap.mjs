import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { hashBytes } from '../../support/fixture-process.mjs';

export function verifyUserProfile(RepositoryRoot, GuestUser) {
    const profile = JSON.parse(fs.readFileSync(path.join(RepositoryRoot, 'docs/etc/evidence/t485-s1/n023-user-guest-exports.json'), 'utf8'));
    const bytes = fs.readFileSync(GuestUser);
    assert.equal(hashBytes(bytes), profile.sha256.toUpperCase(), 'Unexpected XP USER.EXE identity');
    assert.deepEqual(profile.exports.map(entry => entry.ordinal), [32, 46, 58, 157, 263]);
    for (const field of profile.exports) {
        const { fileOffset, hex, offset, jumpTarget, targetHex, ordinal } = field;
        assert(Number.isInteger(fileOffset) && fileOffset >= 0 && /^(?:[\da-f]{2})+$/i.test(hex), 'Invalid profile field: ' + field.name);
        assert.equal(bytes.subarray(fileOffset, fileOffset + hex.length / 2).toString('hex').toLowerCase(),
            hex.toLowerCase(), 'XP USER export differs: ' + field.name);
        checkThunk(bytes, fileOffset, ordinal, fileOffset - offset + jumpTarget, targetHex);
    }
    // Additional offsets belong to this exact, hash-verified XP image.
    for (const [ordinal, fileOffset] of [[17, 0x572b], [179, 0x50dc], [180, 0x57ff]])
        checkThunk(bytes, fileOffset, ordinal);
    return profile;
}

function checkThunk(bytes, entry, ordinal, expected, targetHex) {
    // USER.EXE wrapper restores DX/BP then jumps to the WOW16Call stub.
    const branch = bytes.subarray(entry, entry + 48).indexOf(Buffer.from([0x5a, 0x5d, 0xe9]));
    assert(branch >= 0, 'No thunk jump for USER @' + ordinal);
    const next = entry + branch + 5;
    const target = next + bytes.readInt16LE(next - 2);
    if (targetHex) {
        assert.equal(target, expected);
        assert.equal(bytes.subarray(target, target + targetHex.length / 2).toString('hex'), targetHex);
    }
    // push argument size, push zero, push USER ordinal, far call.
    assert.equal(bytes[target], 0x6a);
    assert.deepEqual(bytes.subarray(target + 2, target + 9),
        Buffer.from([0x68, 0, 0, 0x68, ordinal & 255, ordinal >> 8, 0x9a]));
}

export function verifyClientView(root) {
    const domainFile = 'src/compat/wow/wow_page.c';
    const read = file => fs.readFileSync(path.join(root, file), 'utf8');
    const requirements = {
        [domainFile]: [
            'compat_wow_domain.guest_teb+0x18', 'compat_wow_domain.guest_teb+0x50',
            'int mvdm_softpc_wow_page_domain_client_desktop_ready(void)',
            'int mvdm_softpc_wow_page_domain_set_expected_windows_version',
            'compat_wow_window_record **p=compat_wow_slot(index)', 'if(w&&!IsWindow((HWND)full))',
            'if(ok)(*p)->window=full;'
        ],
        'src/mvdm-guest/wow16/user/init.c': ['NotifyWow(NW_FINALUSERINIT, (LPBYTE)&UserInit16)'],
        'src/mvdm-host/wow32/wuman.c': ['case NW_FINALUSERINIT:', 'pfinit16->lpDWPBits'],
        'src/mvdm-host/wow32/wusercli.c': ['GetCursorPos( &t1 )', 'GetSysColor( INT32(parg16->f1) )',
            'GetSystemMetrics(sm)'],
        'src/compat/wow/handlers.c': ['mvdm_softpc_wow_page_domain_client_desktop_ready()',
            '*out=table;', 'mvdm_softpc_wow_page_domain_window_handle(index)']
    };
    for (const [file, markers] of Object.entries(requirements)) {
        const source = read(file);
        for (const marker of markers) assert(source.includes(marker), file + ' missing ' + marker);
    }
    const owner = read('src/compat/wow/wow_window.c');
    const cleanup = owner.match(/VOID WINAPI compat_wow_user_class_cleanup\([\s\S]*?^}/m)?.[0];
    assert(cleanup && cleanup.includes('compat_wow_class **p=&compat_wow_classes;'));
    assert.match(cleanup, /if\(c->module==module&&UnregisterClassA\(MAKEINTATOM\(c->atom\),module\)\)\{\*p=c->next;free\(c\);\}\s*else p=&c->next;/);
    assert.doesNotMatch(owner, /ICLS_MAX|atomSysClass\[|restore_procs\[/);
    const domain = read(domainFile);
    assert.match(domain, /compat_wow_domain\.guest_teb=compat_wow_domain\.directory\+\(tables\+2\)\*COMPAT_WOW_PAGE_BYTES/);
    assert.match(domain, /table\[14\]=\(teb<<16\)\|0xfff/);
    assert.match(domain, /store_dword\(compat_wow_domain\.guest_teb\+0x50,version\)/);
    assert.match(domain, /mvdm_softpc_wow_page_domain_client_desktop_ready\(void\)\s*\{\s*return compat_wow_softpc_wow_page_domain_active\(\) && compat_wow_domain\.selected &&\s*mvdm_softpc_wow_page_domain_refresh_window\(\(ULONG\)GetDesktopWindow\(\)\)/);
    assert.match(domain, /window_handle\(USHORT index\)[\s\S]*?if\(w&&!IsWindow\(\(HWND\)full\)\)\{\s*\*p=w->next;\s*free\(w\);\s*full=0;/);
    assert.doesNotMatch(domain, /MVDM_SOFTPC_HANDLE_ENTRY_BYTES|guest_windows\[|page_domain_create_desktop_root/,
        'XP USER uses thunks and host identities, not copied NT4 window records');
    const sources = fs.readdirSync(path.join(root, 'src'), { recursive: true, withFileTypes: true })
        .filter(entry => entry.isFile() && entry.name.toLowerCase().endsWith('.c'))
        .map(entry => path.relative(root, path.join(entry.parentPath, entry.name)).split(path.sep).join('/'));
    const external = sources.filter(file =>
        /mvdm_softpc_wow_page_domain_(?:set|clear)_client_desktop\s*\(/i.test(read(file)));
    assert.deepEqual(external, [], 'Unexpected desktop producers');
}
