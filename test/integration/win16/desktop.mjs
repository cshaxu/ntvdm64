import { win16Image } from './images.mjs';
import { recoverDesktop } from './recovery.mjs';
import { writeDocument } from './write.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { copyTestMedia } from '../../support/test-media.mjs';
import { freshEvidence, repo, runOwned } from '../../support/fixture-process.mjs';
import { privateDesktop } from '../../support/integration-process.mjs';
import { withMineObserver } from '../observation/wow-mine-session.mjs';
import { withPhysicalRuntimeStage } from '../observation/runtime-package.mjs';

// The suite process owns the L1 launcher ID. Its live parent supplies
// a distinct ID for this in-process coordinator; the stage checks it before use.
export async function runDesktop(lease, PackageRoot, observer, WindowObserver, monitor, OutputRoot) {
    const instance = process.ppid;
    const root = freshEvidence('OutputRoot', ['--output-root', OutputRoot]);
    const out = file => path.join(root, file);
    const read = file => fs.readFileSync(out(file), 'utf8');
    const tool = name => path.join(repo, name === 'wow-multi-dialog.exe' ? 'assets/test/host' : 'build/.ninja/fixtures-x86', name);
    const sibling = 'CDLPROBE.EXE';
    fs.copyFileSync(win16Image('DIALOG-1.EXE'), out(sibling), fs.constants.COPYFILE_EXCL);

    function checkRetirement(file, worker) {
        const bytes = fs.readFileSync(file);
        assert.equal(bytes.length, 4 * 24);
        const records = Array.from({length: 4}, (_, i) => {
            const start = i * 24;
            assert.equal(bytes.toString('ascii', start, start + 4), 'CDL2');
            const words = Array.from({length: 10}, (_, n) => bytes.readUInt16LE(start + 4 + n * 2));
            assert.equal(words[1], 0, 'Common dialog reported an error');
            return words;
        });
        assert.deepEqual(records.map(r => r[0]), [0, 1, 1, 2]);
        assert.deepEqual(records[2].slice(2, 5), [1, 1, 1]);
        assert.deepEqual(records[2].slice(8), [1, 0], 'Dialog was not destroyed');
        const last = records[3];
        assert.deepEqual(last.slice(2, 6), [2, 1, 2, 1]);
        assert(last[6] && last[7]);
        const task = last[6].toString(16).padStart(8, '0');
        const match = new RegExp('^' + worker + ' TaskRetirement .*task=' + task + ' stage=complete status=0$', 'gim');
        assert.equal(read('lifetime.txt').match(match)?.length, 1, 'Expected one retirement in the live worker');
    }

    // One survivor plus the two clients affected by service loss. Exercise
    // the survivor during that loss, then prove the same board still works.
    await lease(releaseSlot => withPhysicalRuntimeStage(PackageRoot, observer, async (cwd, bin) => {
            copyTestMedia('WIN31', cwd, ['WINMINE.EXE', 'SOL.EXE', 'WRITE.EXE']);
            const env = { ...process.env, ...privateDesktop, TEMP: cwd, TMP: cwd,
                PATH: bin + ';' + path.join(process.env.SystemRoot, 'System32'), MVDM_WOW_WINDOW_TRACE_PATH: out('lifetime.txt') };
            const target = path.join(cwd, 'WINMINE.EXE');
            await withMineObserver(observer, cwd, bin, out('launcher.txt'), {env, target, instance, timeout: 90000}, async session => {
                const pid = String(session.worker), desktop = session.desktop, id = String(instance);
                async function probe(name, exe, args) {
                    const start = performance.now();
                    const result = await runOwned(exe, args, {cwd, env, timeout: 60000});
                    const body = result.stdout + result.stderr;
                    assert.equal(result.exit, 0, name + ' failed: ' + body.trim().replace(/\s+/g, ' ').slice(-410));
                    const owner = body.match(/^(?:Solitaire ready pid|WRITE worker)=(\d+)/m)?.[1] ?? pid;
                    console.log(name, 'worker', owner, 'ms', Math.round(performance.now() - start));
                    return body;
                }

                async function interact() {
                    const baseline = JSON.parse(fs.readFileSync(path.join(repo,
                        'docs/etc/evidence/t492-s1/s3-wow-native-capture-and-frontiers.json'), 'utf8')).frontiers;
                    function signature(name, output) {
                        const saved = baseline.filter(row => row.name === name);
                        assert.equal(saved.length, 1);
                        assert.equal(saved[0].alive, true);
                        assert.match(saved[0].signature, /^visible=1 class=[0-9A-F]+ text=[0-9A-F]+$/);
                        assert(output.split(/\r?\n/).some(line => line.startsWith('window-utf16=') &&
                            line.endsWith(' ' + saved[0].signature)), 'Changed WOW window signature: ' + name);
                    }
                    await probe('menu.log', tool('wow-multi-dialog.exe'), [pid, 'winmine', out('custom.txt'), '1', desktop, '--keep-open']);
                    assert.equal(read('custom.txt').match(/^PASS menu dialog and parent recovery$/gm)?.length, 1);
                    const windows = await probe('windows.txt', fs.realpathSync(WindowObserver), [pid, desktop]);
                    assert(windows.toLowerCase().startsWith('pid=' + pid + ' image=' + path.join(bin, 'ntvdm.exe').toLowerCase() + ' alive=1'));
                    assert(!/open-desktop-error=|enumeration-error=/.test(windows));
                    signature('winmine', windows);

                    signature('write', await writeDocument({probe, tool, cwd, id, pid, desktop}));
                    const sol = await probe('sol.log', tool('wow-sol-options.exe'), ['session', cwd, pid, desktop, out('sol'), id]);
                    assert.equal(sol.match(/^Solitaire ready pid=(\d+)/m)[1], pid);
                    signature('sol', sol);
                    assert.match(sol, /PASS SOL Options command, modal dialog, close and parent recovery/);
                    assert.match(sol, /PASS SOL stock draw, Deal cleared nonempty waste/);
                }
                const results = await Promise.allSettled([
                    recoverDesktop({cwd, bin, observer, tool, out, env, session, monitor, survivor: instance, releaseSlot}).then(releaseSlot),
                    interact()
                ]);
                for (const result of results) if (result.status === 'rejected') throw result.reason;
                const game = await probe('mine.log', tool('wow-mine-host.exe'), [pid, desktop, out('mine'), '0',
                    path.join(bin, 'run16.exe'), path.join(cwd, 'tests', sibling), id]);
                assert.match(game, /PASS flag changed cell\+counter, F2 restored covered cell, left click changed cell/);
                await session.launcherExited();
                checkRetirement(path.join(cwd, 'tests', 'CDLPROBE.BIN'), pid);
            });
        }, {instance, testFiles: [out(sibling)], retireOwnedUsers: true}), 'win16-recovery', 3);
}
