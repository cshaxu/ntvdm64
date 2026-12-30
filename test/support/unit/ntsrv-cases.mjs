// Only group paths which explicitly stop the service. Unclaimed-route handle
// counts, implicit process rundown and the WOW startup paths get fresh processes.
export const serviceScenarioGroups = [
    // These cases use a single pool of suspended peers. Connections, watches
    // and service state are recreated per case. A dead peer is never reused.
    ['frontend-chains', 'frontend-instances', 'parent-resume-origin',
        'shared-worker-residency', 'native-command', 'management-gui',
        'frontend-completion-barrier', 'native-backend',
        'io-authority', 'route-cancellation', 'prepared-native-root-loss'],
    'frontend-unclaimed-stop',
    'frontend-unclaimed-reconnect',
    ['frontend-wait', 'wow-start-late-query'],
    'frontend-wait-worker-loss',
    // The same two identities exercise link state and DOS completion.
    // Only launcher-exit-survival observes a real exit in this batch.
    ['frontend-delegated', 'frontend-wait-root-loss', 'frontend-wait-request-loss', 'frontend-rundown',
        'reenter-before-return', 'reenter-after-return', 'reenter-nested-return',
        'reenter-pending-command', 'reenter-before-increment',
        'launcher-disconnect-survival', 'completion-rundown-race', 'launcher-exit-survival'],
    'default',
    ['frontend-authority', 'native-worker'],
    ['management-frontend-close', 'management-late-worker-close',
        'management-terminate', 'unfinished-worker-exit', 'frontend-root',
        'launcher-completed-rundown', 'completed-worker-loss',
        'launcher-completed-uncollected', 'completed-worker-exit', 'console-identity'],
    ['management-frontend-close-order', 'management-frontend-close-root-loss',
        'management-frontend-prepare-pending', 'management-worker-then-console',
        'management-console-then-worker', 'worker-exit-then-console',
        'console-then-worker-exit', 'worker-console-exit', 'preparing-worker-exit']
];

export const serviceFixtureCases = Object.freeze(serviceScenarioGroups.flat());
