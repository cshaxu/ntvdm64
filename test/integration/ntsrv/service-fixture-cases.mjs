const worker = 'base-client-rpc-first-test.exe';
const broker = 'broker-frontend-bootstrap-test.exe';
export const rpcFixtureCases = {
    'monitor-rpc': 'monitor-rpc-test.exe',
    'ntvwm-execution': worker,
    'ntvwm-public-startup': worker,
    'frontend-root-parent': worker,
    'admitted-vdm': worker,
    'frontend-io-fault': worker,
    'worker-console-exit': worker,
    'rpc-wait-reply': worker,
    'rpc-wait-connect': worker,
    'rpc-wait-disconnect': worker,
    'rpc-wait-loss': worker,
    'rpc-wait-bootstrap': worker,
    bootstrap: broker,
    'startup-rejections': broker,
    'native-io-error': broker,
    'frontend-instances': broker,
    'native-worker-failure': broker,
    'native-completed-worker-loss': broker,
    'worker-loss-park': broker
};
