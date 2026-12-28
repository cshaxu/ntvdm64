// Only group paths which explicitly stop the service. Unclaimed-route handle
// counts, implicit process rundown and the WOW startup paths get fresh processes.
export const serviceScenarioGroups = [
    ['frontend-chains', 'frontend-instances', 'parent-resume-origin'],
    'io-authority',
    ['route-cancellation', 'prepared-native-root-loss'],
    'frontend-unclaimed-stop',
    'frontend-unclaimed-reconnect',
    'frontend-delegated',
    'frontend-wait',
    'frontend-wait-root-loss',
    'frontend-wait-request-loss',
    'frontend-wait-worker-loss',
    'frontend-rundown',
    ['reenter-before-return', 'reenter-after-return', 'reenter-nested-return',
        'reenter-pending-command', 'reenter-before-increment',
        'launcher-completed-rundown', 'completed-worker-loss'],
    'wow-start-late-query',
    'default',
    ['frontend-authority', 'shared-worker-residency', 'native-command', 'native-worker'],
    'management-gui',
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
