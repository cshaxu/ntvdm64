import { checkedPath } from '../support/output-path.mjs';
import fs from 'node:fs';
import path from 'node:path';

const crlf = rows => rows.join('\r\n') + '\r\n';

export function prepareFrontendChain({ kinds, binary, tests, evidence, events, gui, stem = '' }) {
    checkedPath(tests, { mkdir: true });
    const launcher = path.join(binary, 'run16.exe');
    const command = path.join(binary, 'COMMAND.COM');
    const probe = path.join(binary, 'CTEST.EXE');
    const plan = path.join(tests, 'CHAIN.INI');
    const batch = stage => path.join(tests, 'C' + String(stage).padStart(2, '0') + '.BAT');
    const stages = Array.from({ length: kinds.length }, (_, i) => i + 1);
    const expected = [0];
    const commands = [''];
    for (const stage of stages.slice().reverse()) {
        const kind = kinds[stage - 1];
        expected[stage] = kind === 'D' ? 0 : stage === stages.length ? 37 : expected[stage + 1];
        if (kind === 'D') commands[stage] = launcher + ' ' + command + ' /c ' + batch(stage);
        else commands[stage] = launcher + ' ' + (kind === 'G' ? '--wait ' + gui : probe) + ' ' + plan + ' ' + stage;
    }
    const ini = ['[chain]', 'instance=' + process.pid, 'kinds=' + kinds, 'report=' + events];
    for (const stage of stages) {
        ini.push('[' + stage + ']', 'command=' + commands[stage]);
        if (kinds[stage - 1] !== 'D') continue;
        const phase = tag => [
            launcher + ' ' + probe + ' ' + plan + ' ' + stage + ' ' + tag,
            'if errorlevel 1 goto fail', 'echo READY-' + stage + '-' + tag, 'pause',
            'echo ACK-' + stage + '-' + tag, 'pause'
        ];
        const child = stage < stages.length ? [commands[stage + 1],
            'if errorlevel ' + (expected[stage + 1] + 1) + ' goto fail', 'if not errorlevel ' + expected[stage + 1] + ' goto fail'] : [];
        fs.writeFileSync(batch(stage), crlf(['@echo off', 'echo GUEST-STAGE-' + stage + '-ENTER', ...phase('ENTER'),
            ...child, ...phase('RETURN'), 'echo GUEST-STAGE-' + stage + '-RETURN', 'goto end', ':fail',
            'echo CHAIN-FAIL-' + stage, ':end']), 'ascii');
        fs.copyFileSync(batch(stage), path.join(evidence, stem + path.basename(batch(stage))));
    }
    fs.writeFileSync(plan, '\uFEFF' + crlf(ini), 'utf16le');
    fs.copyFileSync(plan, path.join(evidence, stem + 'CHAIN.INI'));
    return { launcher, command, probe, plan, batch, stages, expected };
}
