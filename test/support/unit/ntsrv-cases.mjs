// Only group paths which explicitly stop the service. Unclaimed-route handle
// counts, implicit process rundown and the WOW startup paths get fresh processes.
export const serviceScenarioGroups = [
    // These cases use a single pool of suspended peers. Connections, watches
    // and service state are recreated per case. A dead peer is never reused.
    ['frontend-chains', 'frontend-instances', 'parent-resume-origin',
        'shared-worker-residency', 'native-command', 'management-gui',
        'io-authority', 'route-cancellation', 'prepared-native-root-loss'],
    'frontend-unclaimed-stop',
    'frontend-unclaimed-reconnect',
    'frontend-delegated',
    ['frontend-wait', 'wow-start-late-query'],
    'frontend-wait-root-loss',
    'frontend-wait-request-loss',
    'frontend-wait-worker-loss',
    'frontend-rundown',
    ['reenter-before-return', 'reenter-after-return', 'reenter-nested-return',
        'reenter-pending-command', 'reenter-before-increment',
        'launcher-completed-rundown', 'completed-worker-loss'],
    'default',
    ['frontend-authority', 'native-worker'],
    ['management-frontend-close', 'frontend-completion-barrier', 'management-late-worker-close',
        'management-terminate', 'unfinished-worker-exit', 'native-backend', 'frontend-root',
        'launcher-completed-uncollected', 'completed-worker-exit', 'launcher-exit-survival',
        'launcher-disconnect-survival', 'completion-rundown-race', 'console-identity'],
    ['management-frontend-close-order', 'management-frontend-close-root-loss',
        'management-frontend-prepare-pending', 'management-worker-then-console',
        'management-console-then-worker', 'worker-exit-then-console',
        'console-then-worker-exit', 'worker-console-exit', 'preparing-worker-exit']
];

export const serviceFixtureCases = Object.freeze(serviceScenarioGroups.flat());
