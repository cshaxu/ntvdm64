import assert from 'node:assert/strict';

const taskKinds = new Set(['task', 'init-rollback', 'init-notification', 'start-notification', 'native-send', 'native-reply', 'native-nested', 'native-seen', 'native-identity', 'native-foreign', 'native-indirect', 'task-order']);
export function taskImage(kind) {
    return taskKinds.has(kind) ? 'lifecycle-host-task.exe' : 'lifecycle-' + kind + '.exe';
}

export function verifyTaskWitnesses(kind, has) {
    if (taskKinds.has(kind)) {
        assert(has(/^WOW_TASK_PAIR sent_only=1 quit=39 survivor=7$/), 'Missing task pair and quit ordering');
        assert(has(/^WOW_HOST_TASK checks=[1-9]\d+ reports=2 task=7 version=778$/), 'Missing host task run');
        return;
    }
    if (kind === 'original-hook-cleanup') {
        assert(has(/^WOW_ORIGINAL_HOOK_CLEANUP errors=0 removed=1 foreign_preserved=1 failed_unhook_cleared=1 reusable=1$/));
        return;
    }
    throw new Error('No task contract for ' + kind);
}
