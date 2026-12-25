import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions } from '../../support/fixture-process.mjs';

const { RepositoryRoot } = fixtureOptions(['RepositoryRoot']);
const domain = fs.readFileSync(path.join(RepositoryRoot, 'src/compat/wow/wow_page.c'), 'utf8');
// S16 no longer exposes a rebased NT4 desktop heap. The guest sees the WOW TEB
// and uses host HWNDs via thunks. Validate the producers of those two views together.
assert.match(domain, /compat_wow_domain\.guest_teb=compat_wow_domain\.directory\+\(tables\+2\)\*COMPAT_WOW_PAGE_BYTES/);
assert.match(domain, /table\[14\]=\(teb<<16\)\|0xfff/);
assert.match(domain, /store_dword\(compat_wow_domain\.guest_teb\+0x50,version\)/);
assert.match(domain, /mvdm_softpc_wow_page_domain_client_desktop_ready\(void\)\s*\{\s*return compat_wow_softpc_wow_page_domain_active\(\) && compat_wow_domain\.selected &&\s*mvdm_softpc_wow_page_domain_refresh_window\(\(ULONG\)GetDesktopWindow\(\)\)/);
assert.match(domain, /window_handle\(USHORT index\)[\s\S]*?if\(w&&!IsWindow\(\(HWND\)full\)\)\{\s*\*p=w->next;\s*free\(w\);\s*full=0;/);
console.log(JSON.stringify({ result: 'WOW_CLIENT_VIEW_TRANSLATION_CONTRACT_OK',
    evidenceKind: 'Source check only', desktop: 'native HWND renewed on selected domain',
    guestTebVersion: '003b:0050', staleHandleRejected: true }, null, 2));
