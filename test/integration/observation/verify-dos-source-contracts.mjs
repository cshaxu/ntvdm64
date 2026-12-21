import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, repo } from '../../support/fixture-process.mjs';

const { Suite, RepositoryRoot = repo } = fixtureOptions(['Suite'], ['RepositoryRoot']);
const host = 'src/mvdm-host/softpc.new/host/';
const command = 'src/mvdm-host/dos/command/';
const read = file => fs.readFileSync(path.join(RepositoryRoot, file), 'utf8');
const code = file => read(file).replace(/\/\*[\s\S]*?\*\/|\/\/[^\r\n]*/g, ' ')
    .replace(/^[ \t]*#[ \t]*line[ \t]+\d+[^\r\n]*/gm, ' ');
function region(text, start, stop) {
    const begin = text.indexOf(start), end = text.indexOf(stop, begin + start.length);
    assert(begin >= 0 && end > begin, 'Missing source region: ' + start);
    return text.slice(begin, end);
}
function order(label, text, statements) {
    let cursor = 0;
    for (const statement of statements) {
        const match = statement.exec(text.slice(cursor));
        assert(match, label + ' missing or out of order: ' + statement);
        cursor += match.index + match[0].length;
    }
    console.log('PASS source order: ' + label);
}
function requireSource(text, pattern, label) {
    assert.match(text, pattern, 'Video source contract changed: ' + label);
    console.log('PASS source: ' + label);
}

function handoff() {
    const events = read(host + 'src/nt_event.c');
    const exec = read(command + 'cmdexec.c');
    const misc = read(command + 'cmdmisc.c');
    const start = 'void nt_resume_event_thread(void)';
    const blocked = region(events, 'void nt_block_event_thread(ULONG BlockFlags)', start);
    const resumed = region(events, start, 'SyncBiosKbdLedToKbdDevice(');
    const run = 'VOID cmdExec32 (PCHAR pCmd32, PCHAR pEnv)';
    const execute = region(exec, run, '/* cmdExecComspec32');
    const create = region(exec, 'VOID cmdCreateProcess ( PSTD_HANDLES pStdHandles )', run);
    order('suspend before output drain and native mode restoration', blocked, [
        /SetEvent\(hConsoleSuspend\)/, /WaitForSingleObject\(hConsoleWaitStall/, /stream_io_update\(\)/,
        /ReturnUnusedKeyEvents\(UnusedKeyEvents\)/, /ReturnBiosBufferKeys\(\)/, /FlushMouseEvents\(\)/,
        /SetConsoleMode\(sc.InputHandle,sc.OrgInConsoleMode\)/, /SetConsoleMode\(sc.OutputHandle,sc.OrgOutConsoleMode\)/,
        /SuspendTimerThread\(\)/, /fEventThreadBlock\s*=\s*TRUE/
    ]);
    order('EXEC yields before native thread and original command wait', execute, [
        /nt_block_event_thread\(0\)/, /fBlock\s*=\s*TRUE/, /opennt_create_void_cdecl_parameter_thread\s*\(/, /cmdCreateProcess/,
        /NO_PARENT_TO_WAKE\s*\|\s*RETURN_ON_NO_COMMAND/, /GetNextVDMCommand\s*\(&VDMInfo\)/,
        /if\s*\(VDMInfo.CmdSize\s*>\s*0\)/, /IsRepeatCall\s*=\s*TRUE/,
        /setAL\(\(UCHAR\)dwExitCode32\)/, /nt_resume_event_thread\(\)/
    ]);
    order('native execution remains original re-entry owner', create, [
        /INCREMENT_REENTER_COUNT/, /GetNextVDMCommand/, /CreateProcess\s*\(/, /mvdm_command_native_child_finish\(\)/,
        /ResumeThread\s*\(/, /WaitForSingleObject\(ProcessInformation.hProcess/, /GetExitCodeProcess/,
        /DECREMENT_REENTER_COUNT/, /GetNextVDMCommand/
    ]);
    order('DOS mode setup precedes timer restart', resumed, [
        /SetupConsoleMode\(\)/, /VDDResumeUserHook\(\)/, /ResumeTimerThread\(\)/
    ]);
    order('DOS keyboard recovery precedes input wakeup', events.slice(events.indexOf(start)), [
        /SyncBiosKbdLedToKbdDevice\(\)/, /KbdResume\(\)/, /SetEvent\(hConsoleWait\)/
    ]);
    const queued = region(misc, 'if(!GetNextVDMCommand(&VDMInfo))', '// Sync VDMs enviornment variables')
        .replace(/^[ \t]*#if defined\(NEC_98\)\r?\n[\s\S]*?^[ \t]*#endif \/\/ NEC_98[^\r\n]*\r?\n/gm, '');
    assert.match(queued, /if\(!GetNextVDMCommand\(&VDMInfo\)\).*?if\(fBlock\)\s*\{\s*nt_resume_event_thread\(\);\s*fBlock\s*=\s*FALSE;/s);
    console.log('PASS source order: queued DOS resumes even while native parent remains alive');
}

function video() {
    const header = code(host + 'inc/nt_graph.h');
    requireSource(header, /#define\s+MONO_BITS_PER_PIXEL\s+1\b/i, 'monochrome bitmap is one-bit');
    for (const name of ['CGA', 'EGA', 'VGA'])
        requireSource(header, new RegExp('#define\\s+' + name + '_BITS_PER_PIXEL\\s+8\\b', 'i'), name + ' host bitmap is eight-bit indexed');
    const graph = code(host + 'src/nt_graph.c');
    for (const [pattern, label] of [
        [/biHeight\s*=\s*-height\s*;/i, 'original DIB has top-down height'],
        [/biCompression\s*=\s*BI_RGB\s*;/i, 'uncompressed original host DIB'],
        [/case\s+DIB_PAL_COLORS\s*:.*?tabSize\s*=\s*maxColours\s*\*\s*sizeof\(WORD\)/is, 'palette table uses WORD indices'],
        [/CreateConsoleScreenBuffer\(.*?CONSOLE_GRAPHICS_BUFFER\s*,\s*&sc\.ConsoleBufInfo\)/is, 'original graphics buffer ABI'],
        [/SetConsolePalette\(sc\.ScreenBufHandle,\s*sc\.ColPalette,\s*SYSPAL_STATIC\)/i, 'palette publication uses original buffer'],
        [/paint_screen\s*==\s*nt_paint_funcs->v7vga_hi_graph.*?width\s*=\s*get_bytes_per_line\(\)/is, 'Video7 packed width']
    ]) requireSource(graph, pattern, label);
    const vga = code(host + 'src/nt_vga.c');
    for (const [pattern, label] of [
        [/nt_v7vga_hi_graph_std.*?width\s*=\s*min\(width,\s*sc\.PC_W_Width\s*-\s*screen_x\).*?height\s*=\s*min\(height,\s*sc\.PC_W_Height\s*-\s*screen_y\)/is, 'Video7 DIB bounds'],
        [/GrabMutex\(sc\.ConsoleBufInfo\.hMutex\).*?RelMutex\(sc\.ConsoleBufInfo\.hMutex\).*?InvalidateConsoleDIBits\(sc\.ScreenBufHandle,\s*&rect\)/is, 'bitmap completes before dirty-region publication'],
        [/rect\.Right\s*=\s*rect\.Left\s*\+\s*\(width\s*<<\s*1\)\s*-\s*1/i, 'dirty rectangle right edge is inclusive'],
        [/rect\.Bottom\s*=\s*rect\.Top\s*\+\s*\(height\s*<<\s*1\)\s*-\s*1/i, 'dirty rectangle bottom edge is inclusive']
    ]) requireSource(vga, pattern, label);
    requireSource(code(host + 'src/nt_event.c'),
        /for\s*\(dw\s*=\s*0;\s*dw\s*<\s*EGA_TICK_DELAY\s*&&\s*get_mode_change_required\(\);\s*\+\+dw\)\s*host_graphics_tick\(\);\s*\(\*update_alg\.calc_update\)\(\);/is,
        'final handoff settles pending mode before paint');
    requireSource(code('test/integration/observation/video_graphics_vram.asm'),
        /mov\s+ax,\s*0013h.*?int\s+10h.*?mov\s+ax,\s*0003h.*?int\s+10h/is, 'guest witness returns from mode 13h to text');
}

assert(['handoff', 'video', 'all'].includes(Suite), 'Unknown DOS source suite');
if (Suite !== 'video') handoff();
if (Suite !== 'handoff') video();
console.log('SOURCE ONLY: lexical checks of selected implementation and fixture source');
