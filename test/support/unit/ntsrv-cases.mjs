// Reset service state between scenarios. Keep the two WOW startup paths
// separate because they own the desktop's live WOWEXEC registration.
export const serviceScenarioGroups = [
    // These cases use a single pool of suspended peers. Connections, watches
    // and service state are recreated per case. A dead peer is never reused.
    ['frontend-chains', 'frontend-instances', 'parent-resume-origin',
        'shared-worker-residency', 'native-command', 'management-gui',
        'frontend-completion-barrier', 'native-backend',
        'io-authority', 'route-cancellation', 'prepared-native-root-loss',
        'frontend-unclaimed-stop'],
    // Reconnect needs an empty DOS reservation table after unclaimed stop.
    'frontend-unclaimed-reconnect',
    ['frontend-wait', 'wow-start-late-query'],
    // Once the dead worker's watch has drained, reuse two identities for the
    // remaining link-state scenarios up to the real launcher exit.
    ['frontend-wait-worker-loss', 'frontend-delegated', 'frontend-wait-root-loss', 'frontend-wait-request-loss', 'frontend-rundown',
        'reenter-before-return', 'reenter-after-return', 'reenter-nested-return',
        'reenter-pending-command', 'reenter-before-increment',
        'launcher-disconnect-survival', 'completion-rundown-race', 'launcher-exit-survival'],
    'default',
    ['frontend-authority', 'native-worker',
        'management-frontend-close', 'management-late-worker-close',
        'management-terminate', 'unfinished-worker-exit', 'frontend-root',
        'launcher-completed-rundown', 'completed-worker-loss',
        'launcher-completed-uncollected', 'completed-worker-exit', 'console-identity',
        'management-frontend-close-order', 'management-frontend-close-root-loss',
        'management-frontend-prepare-pending', 'management-worker-then-console',
        'management-console-then-worker', 'worker-exit-then-console',
        'console-then-worker-exit', 'worker-console-exit', 'preparing-worker-exit']
];

export const serviceFixtureCases = Object.freeze(serviceScenarioGroups.flat());
