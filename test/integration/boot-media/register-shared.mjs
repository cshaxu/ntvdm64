import path from 'node:path';
import { gateProgress } from '../../support/gate-budget.mjs';

export function bootTools({ node, integration, sourceArgs, report, release, build }, script) {
    function editors(gate, v, source, options, args = []) {
        const name = 'win' + v + '-vdmboot-windowed-editors';
        return gate(name, releaseCapture => node(integration + script + '.mjs', [
            ...sourceArgs, '--install-source', source, '--output-root', report(name), '--editor-version', v, ...args,
            '--vdmboot-root', release,
            '--frontend-mouse-probe-root', path.join(build, '.ninja/fixtures-x64/mouse-tools')
        ], {
            timeout: 900000,
            ...(options?.resource && gateProgress('startup-capture-released', releaseCapture))
        }), options);
    }

    const relocate = (kind, ...args) => node(integration + 'tools/win-path/verify-relocation.mjs', [
        kind, '--bin', path.join(release,'addon.tools'), '--out', report('relocate-' + kind), ...args
    ]);
    return { editors, relocate };
}
