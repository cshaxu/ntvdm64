import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { repo } from '../../support/fixture-process.mjs';

export function verifyDemSourceContracts(worker) {
    const read = name => fs.readFileSync(path.join(repo, name), 'utf8');
    const dem = name => read('src/mvdm-host/dos/dem/' + name);
    const graph = fs.readFileSync(path.join(worker, 'source-manifest.json'), 'utf8');
    const selected = JSON.parse(graph);
    assert.equal(selected.architecture, 'x86');
    for (const object of ['demdisp', 'demfile']) {
        assert(selected.sources.some(row => row.object === 'obj/dem/' + object + '.obj'), 'Missing selected DEM object: ' + object);
    }

    const dispatch = dem('demdisp.c');
    for (const operation of ['READ', 'WRITE']) {
        assert.match(dispatch, new RegExp('demNotYetImplemented,\\s*//SVC_DEMFAST' + operation, 'i'));
    }
    assert.doesNotMatch(dispatch, /demFastIoUnavailable|\bdemFast(Read|Write)\s*(?:\(|,)/i);
    assert.doesNotMatch(dem('dem.h'), /demFastRead|demFastWrite/i);
    assert.doesNotMatch(graph, /\bdemfastio\.c\b/i);
    const startup = read('src/mvdm-host/softpc.new/host/src/nt_msscs.c');
    const handle = read('src/mvdm-guest/dos/v86/doskrnl/dos/handle.asm');
    assert.match(startup, /fVirtualInt\s*\|=\s*MIPS_BIT_MASK/i);
    assert.match(handle,
        /Procedure FastOrSlow,near.*?test\s+word ptr ds:FIXED_NTVDMSTATE_REL40, MIPS_BIT_MASK.*?jz\s+fos_fast.*?fos_slow:.*?stc.*?fos_fast:.*?ret/is);
    for (const operation of ['READ', 'WRITE']) {
        assert.match(handle, new RegExp('SVC\\s+SVC_DEMFAST' + operation + '\\s*\\r?\\n\\s*jnc.*?HRDSVC\\s+SVC_DEM' + operation, 'is'));
    }
    console.log('PASS original CPU40 slow-I/O selection and dispatch slots');

    const file = dem('demfile.c');
    for (const name of ['GetFreeSftEntry', 'VDDAllocateDosHandle', 'VDDAssociateNtHandle', 'VDDReleaseDosHandle', 'VDDRetrieveNtHandle']) {
        assert.match(file, new RegExp('\\b' + name + '\\b', 'i'), 'Missing original VDD lifecycle symbol: ' + name);
    }
    assert.doesNotMatch(file, /mvdm_vdd_sft_shadow|#if 0\s*\r?\n\s*PDOSSFT GetFreeSftEntry|demSftHeadPointer|sft_head_location/i);
    for (const contract of [/Sim32GetVDMPointer\s*\(pPDB/i, /GetFreeSftEntry\(pSFTHead, &usSFN\)/i,
        /pJFT\[hFile\] = 0xFF/i, /pSFT->SFT_Ref_Count--/i, /extern\s+PDOSSF\s+pSFTHead/i, /pSfFlat\s*=\s*pSFTHead/i]) {
        assert.match(file, contract);
    }
    assert.match(dem('demdata.c'), /PDOSSF\s+pSFTHead\s*=\s*NULL/i);
    assert.match(dem('demgset.c'), /pSFTHead\s*=\s*\(PDOSSF\)\s*GetVDMAddr\(getDS\(\),\(WORD\)pDosWowData->lpSftAddr\)/i);
    assert.doesNotMatch(read('src/mvdm-host/wow32/wkfileio.c'), /mvdm_vdd_sft_shadow_(commit|discard)/i);
    assert.doesNotMatch(graph, /mvdm_vdd_sft_shadow/i);
    console.log('PASS original VDD lifecycle and shared SFT head');
}
