import assert from 'node:assert/strict';

// A native command returns to the initial prompt. Starting another DOS
// shell instead resumes the parent through Return16. Observe both exits.
export function shellSession(root, banner, window) {
    const commands = window ? ['ver'] : [];
    commands.push('missing', 'ver');
    if (!window) commands.push('cd', 'echo %project%', 'command', 'exit');
    commands.push('exit');
    return {
        name: 'shell', text: commands.join('\r') + '\r', lineDelay: 1000,
        variables: { PROJECT: 'DOSWORK' }, expectedGuestError: true,
        markers: [banner], count: window ? 1 : 2, code: window ? 0 : 1,
        exact: window ? [] : [root, 'DOSWORK'],
        verify(screen) {
            assert.match(screen, />missing'missing'isnotrecognizedasaninternalorexternalcommand.*>verMicrosoftWindows\[Version/i);
            if (window) assert.match(screen, />verMicrosoftWindows\[Version.*>missing/i);
            else assert.match(screen, />cd.*>echo%project%DOSWORK.*>command.*>exit.*>exit/i);
        }
    };
}
