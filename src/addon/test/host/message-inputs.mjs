// Message peers take only the Win32 SDK and the fixed guest protocol flags.
const common = ['/MT', '/O2', '/W4', '/WX', 'user32.lib'];
const peer = arch => ['wow_message_peer.c', arch, ...common, '/D_CRT_SECURE_NO_WARNINGS', '/DM4_STRUCTURES'];
const library = (...features) => [...peer('x86'), '/LD', '/D_WINDLL', ...features.map(f => '/D' + f),
    '/link', '/EXPORT:MessagePeer=_MessagePeer@4', '/EXPORT:MessageExtension=_MessageExtension@12'];

const generic = (define, entry = 'RunGenericProbe=_RunGenericProbe@12') => [
    'wow_generic_callback_probe.c', 'x86', '/LD', '/MT', '/O2', '/D_WINDLL',
    '/D' + define, '/link', '/EXPORT:' + entry, '/EXPORT:ResolveGenericSegment=_ResolveGenericSegment@4'];

export const messageInputs = {
    'host/GENHOST.DLL': generic('TEST_GENERIC_NORMAL'),
    'host/exception/GENHOST.DLL': generic('TEST_GUEST_EXCEPTION'),
    'host/mismatch/GENHOST.DLL': generic('TEST_GENERIC_CDECL', 'RunGenericProbe'),
    'host/CARHOST.DLL': ['wow_caret_native_observer.c', 'x86', '/LD', '/MT', '/O2', '/D_WINDLL',
        'user32.lib', '/link', '/EXPORT:CaretObserve=_CaretObserve@12'],
    'host/wow-idle-workers.exe': ['wow_idle_workers_probe.c', 'x86', '/MT', '/O2', '/W4', '/WX'],
    'host/wow-multi-dialog.exe': ['wow_multi_dialog_probe.c', 'x86', ...common,
        '/D_CRT_SECURE_NO_WARNINGS', 'psapi.lib', 'dbghelp.lib'],
    'host/forcedos-parent.exe': ['forcedos_parent_probe.c', 'x86', '/MT'],
    'host/x86/MSGPEER.EXE': [...peer('x86'), '/DMESSAGE_EXTERNAL_PROGRAM'],
    'host/x64/MSGPEER.EXE': [...peer('x64'), '/DMESSAGE_EXTERNAL_PROGRAM'],
    'host/MSGXHOST.EXE': ['wow_cross_worker_probe.c', 'x64', ...common],
    'host/MSGHOST.DLL': library('MESSAGE_EXTERNAL_HOST'),
    'host/MSGHOSTCROSS.DLL': library('MESSAGE_CROSS_WORKER'),
    'host/MSGHOST_pending.DLL': library('MESSAGE_PENDING_SEND'),
    'host/MSGHOST_nonblock.DLL': library('MESSAGE_PENDING_SEND', 'MESSAGE_NONBLOCK_CONTROL'),
    'host/MSGHOST-31.DLL': library('M4_REPLY_PAYLOAD', 'M4_TIMEOUT_PAYLOAD'),
    'host/MSGHOST-294.DLL': library('M4_COPYDATA_PROC32', 'MESSAGE_CONSTRUCTION'),
    'host/MSGHOST-518.DLL': library('CLASSIC_DDE'),
    'host/MSGHOST-1542.DLL': library('CLASSIC_DDE', 'CLASSIC_DDE_TASK_LOSS')
};
