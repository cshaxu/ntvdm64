import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions } from '../../support/fixture-process.mjs';

const { RepositoryRoot } = fixtureOptions(['RepositoryRoot']);
const domain = fs.readFileSync(path.join(RepositoryRoot, 'src/compat/private/wow_page.c'), 'utf8');
// S16 no longer exposes a rebased NT4 desktop heap. The guest sees the WOW TEB
// and per-handle records. Validate the producers of those two views together.
assert.match(domain, /domain\.guest_teb=domain\.directory\+\(tables\+2\)\*PAGE_BYTES/);
assert.match(domain, /table\[14\]=\(teb<<16\)\|0xfff/);
assert.match(domain, /store_dword\(domain\.guest_teb\+0x50,version\)/);
assert.match(domain, /mvdm_softpc_wow_page_domain_client_desktop_ready\(void\)\s*\{\s*return mvdm_softpc_wow_page_domain_active\(\) && domain\.selected &&\s*mvdm_softpc_wow_page_domain_refresh_window\(\(ULONG\)GetDesktopWindow\(\)\)/);
assert.match(domain, /mvdm_softpc_wow_page_domain_borrow_window\(ULONG full\)[^{}]*\{[^{}]*current\(LOWORD\(full\)\);\s*if\(!w \|\| w->window!=full\)return finish\(0,ERROR_INVALID_WINDOW_HANDLE\);/);
console.log(JSON.stringify({ result: 'WOW_CLIENT_VIEW_TRANSLATION_CONTRACT_OK',
    evidenceKind: 'Source check only', desktop: 'native HWND renewed on selected domain',
    guestTebVersion: '003b:0050', staleHandleRejected: true }, null, 2));
