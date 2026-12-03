# Source-contract check; runtime presentation/handoff tests remain separate.
$ErrorActionPreference='Stop'
$repo=(Resolve-Path "$PSScriptRoot/../..").Path
$source=Get-Content "$repo/src/ntvwm-exe/main.c" -Raw
$loop=$source.Substring($source.IndexOf('static DWORD presentation_loop'),$source.IndexOf('static DWORD WINAPI presentation_pump')-$source.IndexOf('static DWORD presentation_loop'))
$events='state->console_close,state->shutdown,state->stop_requested,state->quit,state->io_release,state->route_changed'
if($loop -notmatch ('HANDLE waits\[6\]\s*=\s*\{'+[regex]::Escape($events)+'\};') -or
   $loop -notmatch 'if\(wait==WAIT_OBJECT_0\)ntvwm_close_for_console_shutdown\(state\);'){
    throw 'Console close must precede shutdown, release and route changes'
}
if($loop -notmatch 'timeout=state->presenting && state->users && !state->io_released \? 20 : INFINITE;' -or
   $loop -notmatch 'wait=WaitForMultipleObjects\(6,waits,FALSE,timeout\);' -or
   $loop -notmatch 'if\(wait==WAIT_TIMEOUT && state->presenting && state->users && !state->io_released\)\s*error=ntvwm_presentation_capture\('){
    throw 'Native capture must retain its cancellable 20ms presentation wait'
}
if($loop -match 'ntvwm_presentation_input' -or $source -notmatch 'ntvwm_presentation_input\(' -or
   $source -notmatch 'worker_base_input_watch_create\(state->console_close,state->shutdown,'){
    throw 'Input must use the shared event watcher, never the acquisition timeout'
}
'PASS source contract: native 20ms output-only acquisition, event-driven input, prioritized Console close'
