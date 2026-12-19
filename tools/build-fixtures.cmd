@echo off
setlocal EnableExtensions DisableDelayedExpansion
if not "%~4"=="" exit /b 2
if not "%~2"=="guest-remote" if not "%~2"=="win31-profile" if not "%~2"=="wow-startup-failure" if not "%~2"=="wow-shell-exception" if not "%~2"=="wow-common-return" if not "%~2"=="win101-control-fixtures" if not "%~2"=="ccpu-header-selection" if not "%~2"=="wow-message-transaction" if not "%~2"=="wow-attach-failure" if not "%~2"=="wow-missing-init" if not "%~2"=="wow-callback-abort" if not "%~2"=="media-owner" if not "%~2"=="command-redirection" if not "%~2"=="crt-contracts" if not "%~2"=="crt-missing" if not "%~2"=="crt-duplicate" if not "%~2"=="wow-page-cost" if not "%~2"=="serial-discovery" if not "%~2"=="win16-message" if not "%~2"=="win16-message-guest" if not "%~2"=="win16-print" if not "%~2"=="win16-ole-peer" if not "%~2"=="wow-callback-cost" if not "%~2"=="wow-graph-cost" if not "%~3"=="" exit /b 2
set "SERIAL_OPTION="
set "REMOTE_OPTION=-DNTVDM_REMOTE_ENUM_STATUS=0"
if "%~2"=="win31-profile" if "%~3"=="" exit /b 2
if "%~2"=="win31-profile" goto profile_arguments
goto other_arguments
:profile_arguments
call "%~dp0build\select-cmake.cmd"
if errorlevel 1 exit /b %errorlevel%
if not "%~1"=="x86" exit /b 2
set "PROFILE_PATH=%~3"
if not "%PROFILE_PATH:~1,2%"==":\" if not "%PROFILE_PATH:~1,2%"==":/" exit /b 2
for /f "delims=ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_.:/\- " %%I in ("%PROFILE_PATH%") do exit /b 2
set "PROFILE_PATH=%~f3"
if "%PROFILE_PATH:~3%"=="" exit /b 2
if not "%PROFILE_PATH:~100,1%"=="" exit /b 2
for %%I in ("%~dp0..") do set "NTVDM_ROOT=%%~fI"
set "FIXTURE_BUILD=%NTVDM_ROOT%\build\.ninja\fixture-profiles-nasm\%PROFILE_PATH:~0,1%\%PROFILE_PATH:~3%"
cmake "-DFIXTURE_BUILD=%FIXTURE_BUILD%" -DFIXTURE_TARGET=win31-profile "-DNTVDM_WIN31_INSTALL=%PROFILE_PATH%" -P "%NTVDM_ROOT%\tools\build\BuildFixtureGraph.cmake"
if errorlevel 1 exit /b %errorlevel%
echo NTVDM_PROFILE_BIN=%FIXTURE_BUILD%\guest-probes\win31-profile
exit /b 0
:other_arguments
set "MEDIA_OPTION=-DNTVDM_MEDIA_ORIGINAL_ROOT="
if "%~2"=="guest-remote" goto remote_arguments
if "%~2"=="media-owner" goto media_arguments
if "%~2"=="win16-ole-peer" goto ole_arguments
if "%~2"=="win16-print" goto print_arguments
if "%~2"=="win16-message" goto message_arguments
if "%~2"=="win16-message-guest" goto message_arguments
if not "%~2"=="serial-discovery" goto arguments
if "%~3"=="" exit /b 2
for /f "delims=0123456789" %%I in ("%~3") do exit /b 2
set "SERIAL_MASK=%~3"
if not "%SERIAL_MASK:~3%"=="" exit /b 2
if not "%SERIAL_MASK%"=="0" if "%SERIAL_MASK:~0,1%"=="0" exit /b 2
if %SERIAL_MASK% GTR 511 exit /b 2
set "SERIAL_OPTION=-DNTVDM_SERIAL_MASK=%SERIAL_MASK%"
goto arguments
:remote_arguments
if "%~3"=="" exit /b 2
for /f "delims=0123456789" %%I in ("%~3") do exit /b 2
set "REMOTE_STATUS=%~3"
if not "%REMOTE_STATUS:~10%"=="" exit /b 2
if not "%REMOTE_STATUS%"=="0" if "%REMOTE_STATUS:~0,1%"=="0" exit /b 2
set "REMOTE_OPTION=-DNTVDM_REMOTE_ENUM_STATUS=%REMOTE_STATUS%"
goto arguments
:message_arguments
if "%~3"=="" exit /b 2
for /f "delims=0123456789" %%I in ("%~3") do exit /b 2
set "MESSAGE_MASK=%~3"
if not "%MESSAGE_MASK:~4%"=="" exit /b 2
if not "%MESSAGE_MASK%"=="0" if "%MESSAGE_MASK:~0,1%"=="0" exit /b 2
if %MESSAGE_MASK% GTR 8191 exit /b 2
set "SERIAL_OPTION=-DNTVDM_MESSAGE_MASK=%MESSAGE_MASK%"
goto arguments
:print_arguments
if "%~3"=="" exit /b 2
set SERIAL_OPTION="-DNTVDM_PRINT_OUTPUT_DIR=%~3"
goto arguments
:media_arguments
if "%~3"=="" exit /b 2
if not exist "%~3\dos\dem\demgset.c" exit /b 2
if not exist "%~3\dos\dem\dosdef.h" exit /b 2
set MEDIA_OPTION="-DNTVDM_MEDIA_ORIGINAL_ROOT=%~3"
goto arguments
:ole_arguments
if "%~3"=="" exit /b 2
if not exist "%~3\wow32.dll.map" exit /b 2
if not exist "%~3\wow32.dll" exit /b 2
set SERIAL_OPTION="-DNTVDM_OLE_PROVIDER=%~3"
:arguments
if not "%~1"=="x86" if not "%~1"=="x64" exit /b 2
set "TARGET=%~2"
if not defined TARGET set "TARGET=guest-memory"
set "SELECTED="
if "%~1"=="x86" for %%T in (drive-device-map-query drive-guest-paths drive-native-launch drive-native-pair drive-niddb-drives drive-niddb-selector drive-ordered-command drive-path-boundary drive-retire drive-search-native wow-timeline-probe) do if "%TARGET%"=="%%T" set "SELECTED=1"
if "%~1"=="x64" for %%T in (drive-guest drive-setup-stage2 drive-snapshot) do if "%TARGET%"=="%%T" set "SELECTED=1"
if "%TARGET%"=="mouse-callback-reentry" set "SELECTED=1"
if "%TARGET%"=="mouse-callback-reentry" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="native-hook-packet" set "SELECTED=1"
if "%TARGET%"=="application-search-test" set "SELECTED=1"
if "%TARGET%"=="package-rpc-client" set "SELECTED=1"
if "%TARGET%"=="package-rpc-client" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="package-identity" set "SELECTED=1"
if "%TARGET%"=="package-identity" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="broker-protocol-fixtures" set "SELECTED=1"
if "%TARGET%"=="broker-protocol-fixtures" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="broker-resource-fixtures" set "SELECTED=1"
if "%TARGET%"=="broker-resource-fixtures" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="broker-original-fixtures" set "SELECTED=1"
if "%TARGET%"=="broker-original-fixtures" if not "%~1"=="x86" exit /b 2
for %%T in (wow-gdi-alias wow-hard-error-decoder wow-hook-native-binding wow-registry-provider) do if "%TARGET%"=="%%T" set "SELECTED=1"
if "%TARGET%"=="wow-hard-error-decoder" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="wow-hook-native-binding" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="wow-start-glass" set "SELECTED=1"
if "%TARGET%"=="wow-start-glass" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="wow-start-glass-forwarding" set "SELECTED=1"
if "%TARGET%"=="wow-reverse-construction" set "SELECTED=1"
if "%TARGET%"=="wow-reverse-construction" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="wow-resource-calls" set "SELECTED=1"
if "%TARGET%"=="wow-resource-calls" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="wow-cursor-resource-route" set "SELECTED=1"
if "%TARGET%"=="wow-reply-payload" set "SELECTED=1"
if "%TARGET%"=="wow-reply-payload" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="wow-return-unwind" set "SELECTED=1"
if "%TARGET%"=="wow-return-unwind" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="wow-print-provider" set "SELECTED=1"
if "%TARGET%"=="wow-print-provider" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="wow-parameter-map" set "SELECTED=1"
if "%TARGET%"=="wow-parameter-map" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="wow-owned-read" set "SELECTED=1"
if "%TARGET%"=="wow-owned-read" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="wow-capture-required-root" set "SELECTED=1"
if "%TARGET%"=="wow-capture-required-root" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="wow-capture-contracts" set "SELECTED=1"
if "%TARGET%"=="wow-capture-contracts" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="wow-message-construction" set "SELECTED=1"
if "%TARGET%"=="wow-message-construction" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="wow-dde" set "SELECTED=1"
if "%TARGET%"=="wow-dde" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="wow-copydata-lifetime" set "SELECTED=1"
if "%TARGET%"=="wow-copydata-lifetime" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="wow-common-dialog" set "SELECTED=1"
if "%TARGET%"=="wow-common-dialog" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="wow-callback-abort-ccpu" set "SELECTED=1"
if "%TARGET%"=="wow-callback-abort-ccpu" if not "%~1"=="x86" exit /b 2
for %%T in (wow-creation wow-creation-hook wow-creation-menu wow-creation-idle wow-creation-common-dialog) do if "%TARGET%"=="%%T" set "SELECTED=1"
if "%TARGET:~0,12%"=="wow-creation" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="wow-extension-contracts" set "SELECTED=1"
if "%TARGET%"=="wow-extension-contracts" if not "%~1"=="x86" exit /b 2
for %%I in (wow-public-memory-abi wow-registry-shutdown) do if "%TARGET%"=="%%I" set "SELECTED=1"
for %%I in (wow-public-memory-abi wow-registry-shutdown) do if "%TARGET%"=="%%I" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="wow-winsock-provider" set "SELECTED=1"
if "%TARGET%"=="wow-winsock-provider" if not "%~1"=="x86" exit /b 2
for %%I in (wow-lifecycle-task wow-lifecycle-retirement-lock wow-lifecycle-init-rollback wow-lifecycle-native-send wow-lifecycle-native-reply wow-lifecycle-native-nested wow-lifecycle-native-seen wow-lifecycle-native-identity wow-lifecycle-native-foreign wow-lifecycle-native-indirect wow-lifecycle-original-hook-cleanup wow-lifecycle-task-order wow-lifecycle-thunk-scope wow-lifecycle-start-notification wow-lifecycle-menu-cleanup wow-lifecycle-class-client wow-lifecycle-class-query wow-lifecycle-class-lifetime wow-lifecycle-process-retirement wow-lifecycle-init-notification wow-lifecycle-native-dispatch-gate wow-lifecycle-window-procedure wow-lifecycle-window-borrow wow-lifecycle-graph-snapshot wow-lifecycle-standard-class wow-lifecycle-class-procedure wow-lifecycle-native-creation wow-lifecycle-creation-unwind wow-lifecycle-window-reclaim wow-lifecycle-menu-resource wow-lifecycle-original-modal wow-lifecycle-initial-publication wow-lifecycle-dialog-lifecycle wow-lifecycle-terminal-schedule wow-lifecycle-callback-graph wow-lifecycle-hook-graph) do if "%TARGET%"=="%%I" set "SELECTED=1"
if "%TARGET:~0,14%"=="wow-lifecycle-" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="wow-task-close-result" set "SELECTED=1"
for %%I in (wow-user-declarations wow-user-capacity-overflow) do if "%TARGET%"=="%%I" set "SELECTED=1"
for %%I in (wow-user-declarations wow-user-capacity-overflow) do if "%TARGET%"=="%%I" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="wow-task-close-result" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="wow-shell-callback" set "SELECTED=1"
if "%TARGET%"=="wow-shell-callback" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="wow-native-references" set "SELECTED=1"
if "%TARGET%"=="wow-native-references" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="wow-module-alias" set "SELECTED=1"
if "%TARGET%"=="wow-module-alias" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="wow-dispatch-exception" set "SELECTED=1"
if "%TARGET%"=="wow-dispatch-exception" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="wow-bitmap" set "SELECTED=1"
if "%TARGET%"=="wow-bitmap" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="wow-accelerator" set "SELECTED=1"
if "%TARGET%"=="wow-accelerator" if not "%~1"=="x86" exit /b 2
for %%T in (softpc-observer-error software-video-publisher) do if "%TARGET%"=="%%T" set "SELECTED=1"
if "%TARGET%"=="softpc-contracts" set "SELECTED=1"
if "%TARGET%"=="netlib-packstr" set "SELECTED=1"
if "%TARGET%"=="vjoy-gameport" set "SELECTED=1"
if "%TARGET%"=="vjoy-gameport" if not "%~1"=="x86" exit /b 2
for %%I in (modesw-guard-1 modesw-guard-2 modesw-guard-1-negative modesw-guard-2-negative) do if "%TARGET%"=="%%I" set "SELECTED=1"
for %%I in (modesw-guard-1 modesw-guard-2 modesw-guard-1-negative modesw-guard-2-negative) do if "%TARGET%"=="%%I" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="netlib-packstr" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="softpc-contracts" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="serial-medium" set "SELECTED=1"
if "%TARGET%"=="serial-medium" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="serial-baud" set "SELECTED=1"
if "%TARGET%"=="serial-baud" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="serial-provider-units" set "SELECTED=1"
if "%TARGET%"=="serial-provider-units" if not "%~1"=="x86" exit /b 2
for %%T in (redirector-remote-name redirector-server-enum) do if "%TARGET%"=="%%T" set "SELECTED=1"
if "%TARGET%"=="redirector-remote-name" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="redirector-server-enum" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="video7-packed-painter" set "SELECTED=1"
if "%TARGET%"=="video7-packed-painter" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="planar-painter" set "SELECTED=1"
if "%TARGET%"=="planar-painter" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="ntvwm-modern-edit-mouse" set "SELECTED=1"
if "%TARGET%"=="ntvwm-modern-edit-mouse" if not "%~1"=="x64" exit /b 2
if "%TARGET%"=="niddb-no-retry" set "SELECTED=1"
if "%TARGET%"=="niddb-no-retry" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="dpmi-buffer-state" set "SELECTED=1"
if "%TARGET%"=="dpmi-buffer-state" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="dem-directory-reset" set "SELECTED=1"
if "%TARGET%"=="dem-directory-reset" if not "%~1"=="x86" exit /b 2
for %%I in (console-graphics-publication timer-service-order console-input-batch) do if "%TARGET%"=="%%I" set "SELECTED=1"
for %%I in (wow-message-construction-contract wow-message-transaction-contract) do if "%TARGET%"=="%%I" set "SELECTED=1"
for %%I in (wow-message-construction-contract wow-message-transaction-contract) do if "%TARGET%"=="%%I" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="console-snapshot-test" set "SELECTED=1"
if "%TARGET%"=="console-resize-contract" set "SELECTED=1"
if "%TARGET%"=="console-input-batch" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="media-owner" set "SELECTED=1"
if "%TARGET%"=="media-owner" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="wow-thunk-nls" set "SELECTED=1"
if "%TARGET%"=="wow-thunk-nls" if not "%~1"=="x86" exit /b 2
for %%I in (crt-contracts crt-missing crt-duplicate) do if "%TARGET%"=="%%I" set "SELECTED=1"
for %%I in (crt-contracts crt-missing crt-duplicate) do if "%TARGET%"=="%%I" if not "%~1"=="x86" exit /b 2
for %%I in (win31-startup win31-external win31-patinvert win95-rmm win31-empty-profile win31-empty-dde) do if "%TARGET%"=="%%I" set "SELECTED=1"
for %%I in (win31-matrix win31-dosonly win95-guest-only interrupt-observer guest-api guest-profiles guest-forcedos guest-memory-transition guest-remote) do if "%TARGET%"=="%%I" set "SELECTED=1"
rem W31CHECK and W31DOS are NASM flat binaries, independent of the host tool architecture.
for %%I in (win95-guest-only interrupt-observer guest-api guest-profiles guest-forcedos guest-memory-transition guest-remote) do if "%TARGET%"=="%%I" if not "%~1"=="x86" exit /b 2
for %%I in (wow-sol-gameplay wow-sol-options wow-write-lifecycle) do if "%TARGET%"=="%%I" set "SELECTED=1"
for %%I in (wow-sol-gameplay wow-sol-options wow-write-lifecycle) do if "%TARGET%"=="%%I" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="wow-page-cost-unit" set "SELECTED=1"
if "%TARGET%"=="wow-page-cost-unit" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="wow-page-cost" set "SELECTED=1"
if "%TARGET%"=="wow-page-cost" if not "%~1"=="x86" exit /b 2
for %%I in (wow-multi-dialog wow-observer-probes) do if "%TARGET%"=="%%I" set "SELECTED=1"
for %%I in (wow-multi-dialog wow-observer-probes) do if "%TARGET%"=="%%I" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="ccpu-alu-oracle" set "SELECTED=1"
if "%TARGET%"=="ccpu-alu-oracle" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="native-vt-producer" set "SELECTED=1"
if "%TARGET%"=="native-vt-verifier" if "%~1"=="x64" set "SELECTED=1"
if "%TARGET%"=="guest-tree-copy" if "%~1"=="x64" set "SELECTED=1"
if "%TARGET%"=="serial-port-mask" set "SELECTED=1"
if "%TARGET%"=="wow-entry-abi" set "SELECTED=1"
if "%TARGET%"=="wow-entry-abi" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="logon-environment" set "SELECTED=1"
if "%TARGET%"=="rtl-counted-oem" set "SELECTED=1"
if "%TARGET%"=="monitor-printer" set "SELECTED=1"
if "%TARGET%"=="audio-output-observer" set "SELECTED=1"
if "%TARGET%"=="ems-rollback" set "SELECTED=1"
if "%TARGET%"=="pit2-gate" set "SELECTED=1"
if "%TARGET%"=="sound-midi" set "SELECTED=1"
if "%TARGET%"=="ems-rollback" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="pit2-gate" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="sound-midi" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="sound-dma-physical" set "SELECTED=1"
if "%TARGET%"=="sound-dma-physical" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="guest-lfn" set "SELECTED=1"
if "%TARGET%"=="native-modal-probes" set "SELECTED=1"
if "%TARGET%"=="native-modal-probes" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="ntvwm-carrier-game" set "SELECTED=1"
if "%TARGET%"=="ntvwm-carrier-game" if not "%~1"=="x64" exit /b 2
if "%TARGET%"=="win31-probe-paths" set "SELECTED=1"
if "%TARGET%"=="addon-publication-file-lock" set "SELECTED=1"
if "%TARGET%"=="startup-modal-fixture" set "SELECTED=1"
if "%TARGET%"=="window-inspector" set "SELECTED=1"
if "%TARGET%"=="window-inspector" if not "%~1"=="x64" exit /b 2
if "%TARGET%"=="tabstop-reader" set "SELECTED=1"
if "%TARGET%"=="tabstop-reader" if not "%~1"=="x64" exit /b 2
if "%TARGET%"=="wow-latency-probes" set "SELECTED=1"
if "%TARGET%"=="wow-latency-probes" if not "%~1"=="x86" exit /b 2
for %%I in (wow-mine-host wow-mine-probes wow-generic-normal wow-generic-mismatch) do if "%TARGET%"=="%%I" set "SELECTED=1"
for %%I in (wow-mine-host wow-mine-probes wow-generic-normal wow-generic-mismatch) do if "%TARGET%"=="%%I" if not "%~1"=="x86" exit /b 2
for %%I in (wow-idle-hosts wow-idle-probes) do if "%TARGET%"=="%%I" set "SELECTED=1"
for %%I in (wow-idle-hosts wow-idle-probes) do if "%TARGET%"=="%%I" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="wow-file-cache" set "SELECTED=1"
if "%TARGET%"=="wow-file-cache" if not "%~1"=="x86" exit /b 2
for %%I in (wow_capture_native_control wow-message-external wow-message-cross wow-message-pending) do if "%TARGET%"=="%%I" set "SELECTED=1"
if "%TARGET%"=="wow-edit-contracts" set "SELECTED=1"
if "%TARGET%"=="wow-edit-contracts" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="wow-clipboard-probes" set "SELECTED=1"
if "%TARGET%"=="wow-clipboard-probes" if not "%~1"=="x86" exit /b 2
for %%I in (wow-callback-cost wow-callback-cost-unit wow-graph-cost wow-graph-cost-unit) do if "%TARGET%"=="%%I" set "SELECTED=1"
for %%I in (wow-callback-cost wow-callback-cost-unit wow-graph-cost wow-graph-cost-unit) do if "%TARGET%"=="%%I" if not "%~1"=="x86" exit /b 2
for %%I in (win16-shell-probes win16-ole-peer) do if "%TARGET%"=="%%I" set "SELECTED=1"
for %%I in (win16-shell-probes win16-ole-peer) do if "%TARGET%"=="%%I" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="win16-print" set "SELECTED=1"
if "%TARGET%"=="win16-print" if not "%~1"=="x86" exit /b 2
for %%I in (win16-message win16-message-guest) do if "%TARGET%"=="%%I" set "SELECTED=1"
for %%I in (win16-message win16-message-guest) do if "%TARGET%"=="%%I" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="wow-callback-frame-abi" if "%~1"=="x86" set "SELECTED=1"
for %%I in (guest-memory redirector-async guest-location wow-callback-frame xms-mapped redirector-contract xms-startup redirector-guest-copy) do if "%TARGET%"=="%%I" set "SELECTED=1"
for %%I in (guest-probes guest-redir guest-video-int10 guest-video-direct guest-video-graphics guest-video-handshake guest-system guest-keymouse guest-bios guest-support guest-disks guest-comms guest-comms-medium guest-dem guest-command guest-vdd command-tools) do if "%TARGET%"=="%%I" set "SELECTED=1"
if "%TARGET%"=="memory-profiles" set "SELECTED=1"
if "%TARGET%"=="system-fixtures" set "SELECTED=1"
if "%TARGET%"=="original-mouse-units" set "SELECTED=1"
if "%TARGET%"=="original-mouse-units" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="dos_find_layout_fixture" set "SELECTED=1"
if "%TARGET%"=="dos_find_layout_fixture" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="vdm_control_fixture" set "SELECTED=1"
for %%I in (base_sound_sentry_fixture original_sound_sentry_fixture ntioapi_native_fixture) do if "%TARGET%"=="%%I" set "SELECTED=1"
if "%TARGET%"=="redirector-lifecycle" set "SELECTED=1"
if "%TARGET%"=="package-resources" set "SELECTED=1"
for %%I in (softpc-firmware-resource-fixture softpc-wow-boot-environment-fixture) do if "%TARGET%"=="%%I" set "SELECTED=1"
if "%TARGET%"=="base-console-handle-contract" set "SELECTED=1"
if "%TARGET%"=="thread-lifecycle" set "SELECTED=1"
if "%TARGET%"=="physical-mapping-units" set "SELECTED=1"
if "%TARGET%"=="standalone-cleanup" set "SELECTED=1"
if "%TARGET%"=="native-join" set "SELECTED=1"
if "%TARGET%"=="thread-join-units" set "SELECTED=1"
if "%TARGET%"=="ntvwm-carrier-order" set "SELECTED=1"
if "%TARGET%"=="keyboard-contracts" set "SELECTED=1"
if "%TARGET%"=="win95-probes" if "%~1"=="x86" set "SELECTED=1"
if "%TARGET%"=="win95-bootlogo-snapshot" if "%~1"=="x64" set "SELECTED=1"
if "%TARGET%"=="ccpu-paged-snapshot" if "%~1"=="x64" set "SELECTED=1"
if "%TARGET%"=="win95-lfncmp95" if "%~1"=="x86" set "SELECTED=1"
if "%TARGET%"=="win95-lfnapi" if "%~1"=="x86" set "SELECTED=1"
if "%TARGET%"=="win95-lfnpath" if "%~1"=="x86" set "SELECTED=1"
if "%TARGET%"=="win95-jft" if "%~1"=="x86" set "SELECTED=1"
if "%TARGET%"=="lfn-vdd-unavailable" if "%~1"=="x86" set "SELECTED=1"
for %%I in (wow-callback-abort wow-attach-failure wow-missing-init wow-message-transaction wow-window-sizing wow-startup-failure wow-shell-exception wow-common-return) do if "%TARGET%"=="%%I" if "%~1"=="x86" set "SELECTED=1"
if "%TARGET%"=="window-contracts" set "SELECTED=1"
if "%TARGET%"=="native-input-geometry" set "SELECTED=1"
if "%TARGET%"=="frontend-library" if "%~1"=="x86" set "SELECTED=1"
if "%TARGET%"=="native-payload-probes" set "SELECTED=1"
if "%TARGET%"=="wow-session-contracts" set "SELECTED=1"
for %%I in (wow-environment-clone wow-font-contracts wow-metafile-host wow-controlled-boundaries redir-contracts wow-dib-contracts wow-output-contracts wow-provider-contracts wow-file-contracts presentation-contract-all presentation-contract-font presentation-contract-startup presentation-contract-stream) do if "%TARGET%"=="%%I" set "SELECTED=1"
for %%I in (wow-environment-clone wow-font-contracts wow-metafile-host wow-controlled-boundaries redir-contracts wow-dib-contracts wow-output-contracts wow-provider-contracts wow-file-contracts presentation-contract-all presentation-contract-font presentation-contract-startup presentation-contract-stream) do if "%TARGET%"=="%%I" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="native-guest-output" set "SELECTED=1"
if "%TARGET%"=="native-guest-output" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="console-api-probes" set "SELECTED=1"
for %%I in (observer-console observer-palette observer-guard-win101 observer-guard-win31 console-api-late-contract) do if "%TARGET%"=="%%I" set "SELECTED=1"
if "%TARGET%"=="clipboard-epoch" set "SELECTED=1"
if "%TARGET%"=="wow-control-draw-resources" set "SELECTED=1"
set "CONTROL_UNIT_TARGETS=original-large-string-unit wow-def-window-bits-unit original-default-messages-unit wow-default-original-fixture-unit wow-default-window-binding-fixture-unit wow-dialog-call-fixture-unit wow-dialog-context-fixture-unit dialog-creation-entry-unit dialog-keyboard-boundary dialog-template-boundary"
set "CONTROL_UNIT_TARGETS=%CONTROL_UNIT_TARGETS% edit-conversion-unit edit-drawing-resource-boundary original-edit-memory-unit"
set "CONTROL_UNIT_TARGETS=%CONTROL_UNIT_TARGETS% original-dde-data-boundary original-user-capture-boundary window-access-boundary"
for %%T in (%CONTROL_UNIT_TARGETS%) do if "%TARGET%"=="%%T" if not "%~1"=="x86" exit /b 2
for %%T in (%CONTROL_UNIT_TARGETS%) do if "%TARGET%"=="%%T" set "SELECTED=1"
if "%TARGET%"=="cpu-guest-probes" set "SELECTED=1"
if "%TARGET%"=="cpu-guest-probes" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="pic-bios-contracts" set "SELECTED=1"
if "%TARGET%"=="command-keyboard-shadow" set "SELECTED=1"
if "%TARGET%"=="command-keyboard-shadow" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="serial-discovery" set "SELECTED=1"
if "%TARGET%"=="serial-discovery" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="win16-probes" set "SELECTED=1"
if "%TARGET%"=="win16-probes" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="win16-discovery" set "SELECTED=1"
if "%TARGET%"=="win16-discovery" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="pic-bios-contracts" if not "%~1"=="x86" exit /b 2
for %%I in (host-cpu-endian host-cpu-endian-default host-cpu-endian-reject) do if "%TARGET%"=="%%I" set "SELECTED=1"
if "%TARGET%"=="console-api-probes" if not "%~1"=="x64" exit /b 2
if "%TARGET%"=="dos-observation-probes" set "SELECTED=1"
if "%TARGET%"=="dos-observation-probes" if not "%~1"=="x64" exit /b 2
if "%TARGET%"=="frontend-lifetime" set "SELECTED=1"
if "%TARGET%"=="frontend-lifetime" if not "%~1"=="x64" exit /b 2
if "%TARGET%"=="frame-codepage" set "SELECTED=1"
if "%TARGET%"=="private-mouse-tools" set "SELECTED=1"
if "%TARGET%"=="private-mouse-tools" if not "%~1"=="x64" exit /b 2
if "%TARGET%"=="native-input-contracts" set "SELECTED=1"
if "%TARGET%"=="native-input-contracts" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="keyboard-contracts" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="console-contracts" set "SELECTED=1"
for %%T in (host-thread-boundaries ccpu-monitor-boundary ccpu-debug-context) do if "%TARGET%"=="%%T" set "SELECTED=1"
if "%TARGET%"=="ccpu-callback" set "SELECTED=1"
for %%T in (wow-controls style-notification-research dialog-native-owner-research class-address-research cpd-normalization-research button-focus-research) do if "%TARGET%"=="%%T" set "SELECTED=1"
for %%T in (wow-controls style-notification-research dialog-native-owner-research class-address-research cpd-normalization-research button-focus-research) do if "%TARGET%"=="%%T" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="ccpu-callback" if not "%~1"=="x86" exit /b 2
for %%T in (host-thread-boundaries ccpu-monitor-boundary ccpu-debug-context) do if "%TARGET%"=="%%T" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="console-contracts" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="observation-tools" set "SELECTED=1"
if "%TARGET%"=="input-milestone-test" set "SELECTED=1"
if "%TARGET%"=="oem-tests" set "SELECTED=1"
for %%I in (xms-allocation xms-move) do if "%TARGET%"=="%%I" set "SELECTED=1"
for %%I in (xms-allocation xms-move) do if "%TARGET%"=="%%I" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="oem-tests" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="command-initialization" set "SELECTED=1"
if "%TARGET%"=="command-launch" set "SELECTED=1"
if "%TARGET%"=="worker-diagnostics" set "SELECTED=1"
if "%TARGET%"=="dos-identity-observer" if "%~1"=="x86" set "SELECTED=1"
if "%TARGET%"=="vm-continuation-observer" if "%~1"=="x86" set "SELECTED=1"
if "%TARGET%"=="version-negatives" set "SELECTED=1"
if "%TARGET%"=="version-negatives" if not "%~1"=="x64" exit /b 2
if "%TARGET%"=="native-diagnostics" set "SELECTED=1"
if "%TARGET%"=="native-diagnostics" if not "%~1"=="x64" exit /b 2
for %%I in (dpmi-contracts ccpu-port-privilege dpmi-swint-selected pm-entry-contract) do if "%TARGET%"=="%%I" set "SELECTED=1"
for %%I in (dpmi-contracts ccpu-port-privilege dpmi-swint-selected pm-entry-contract) do if "%TARGET%"=="%%I" if not "%~1"=="x86" exit /b 2
for %%I in (cpu-contracts ccpu-neg64 ccpu-neg64-negative ccpu-leaf ccpu-leaf-negative ccpu-notification ccpu-event-consumers native-int-prefix) do if "%TARGET%"=="%%I" set "SELECTED=1"
for %%I in (cpu-contracts ccpu-neg64 ccpu-neg64-negative ccpu-leaf ccpu-leaf-negative ccpu-notification ccpu-event-consumers native-int-prefix) do if "%TARGET%"=="%%I" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="worker-diagnostics" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="command-launch" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="command-initialization" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="dem-declarations" set "SELECTED=1"
if "%TARGET%"=="dem-declarations" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="command-redirection" set "SELECTED=1"
if "%TARGET%"=="command-redirection" if not "%~1"=="x86" exit /b 2
for %%I in (redirector-providers redirector-capacity server-enum-unit) do if "%TARGET%"=="%%I" set "SELECTED=1"
for %%I in (redirector-providers server-enum-unit) do if "%TARGET%"=="%%I" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="suballoc-lifecycle" set "SELECTED=1"
if "%TARGET%"=="suballoc-lifecycle" if not "%~1"=="x86" exit /b 2
for %%I in (window-render worker-primitives worker-primitives-high-resolution) do if "%TARGET%"=="%%I" set "SELECTED=1"
if "%TARGET%"=="ccpu-header-selection" if "%~1"=="x86" set "SELECTED=1"
if "%TARGET%"=="win101-control-fixtures" if "%~1"=="x86" set "SELECTED=1"
for %%I in (base-classifier-path base-resource base-vdm-config) do if "%TARGET%"=="%%I" set "SELECTED=1"
if "%TARGET%"=="blocked-video-tick" set "SELECTED=1"
if "%TARGET%"=="monitor-rpc-test.exe" if "%~1"=="x64" set "SELECTED=1"
if not defined SELECTED exit /b 2
if "%TARGET%"=="xms-mapped" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="xms-startup" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="command-tools" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="guest-keymouse" if not "%~1"=="x86" exit /b 2
if "%TARGET%"=="memory-profiles" if not "%~1"=="x86" exit /b 2
for %%I in ("%~dp0..") do set "NTVDM_ROOT=%%~fI"
if not defined NTVDM_VSDEVCMD set "NTVDM_VSDEVCMD=C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\Tools\VsDevCmd.bat"
if "%TARGET%"=="window-contracts" call "%~dp0build\bootstrap.cmd"
if "%TARGET%"=="window-contracts" if errorlevel 1 exit /b %errorlevel%
call "%~dp0build\msvc.cmd" %~1 "%NTVDM_VSDEVCMD%"
if errorlevel 1 exit /b %errorlevel%
for %%I in (wow_capture_native_control wow-message-external wow-message-cross wow-message-pending) do if "%TARGET%"=="%%I" goto message_native
if "%TARGET%"=="ccpu-header-selection" goto worker_existing
if "%TARGET%"=="win101-control-fixtures" goto worker_existing
if "%TARGET%"=="monitor-rpc-test.exe" (
  cmake --build "%NTVDM_ROOT%\build\.ninja\msvc-x64-release\monitor" --target monitor-rpc-test.exe
  if errorlevel 1 exit /b 1
  exit /b 0
)
if "%TARGET%"=="oem-tests" goto worker
for %%I in (xms-allocation xms-move) do if "%TARGET%"=="%%I" goto worker
if "%TARGET:~0,12%"=="wow-creation" goto wowcallback
if "%TARGET%"=="wow-extension-contracts" goto wowcallback
for %%I in (wow-public-memory-abi wow-registry-shutdown) do if "%TARGET%"=="%%I" goto wowcallback
if "%TARGET:~0,14%"=="wow-lifecycle-" goto lifecycle
if "%TARGET%"=="wow-task-close-result" goto wowcallback
for %%I in (wow-user-declarations wow-user-capacity-overflow) do if "%TARGET%"=="%%I" goto wowcallback
if "%TARGET%"=="wow-shell-callback" goto wowcallback
if "%TARGET%"=="wow-native-references" goto wowcallback
if "%TARGET%"=="wow-module-alias" goto wowcallback
if "%TARGET%"=="wow-dispatch-exception" goto wowcallback
if "%TARGET%"=="wow-bitmap" goto wowcallback
if "%TARGET%"=="wow-callback-cost" goto wowcallback
if "%TARGET%"=="wow-graph-cost" goto wowcallback
for %%I in (wow-callback-abort wow-attach-failure wow-missing-init wow-message-transaction wow-window-sizing wow-startup-failure wow-shell-exception wow-common-return) do if "%TARGET%"=="%%I" goto wowcallback
for %%I in (crt-contracts crt-missing crt-duplicate) do if "%TARGET%"=="%%I" goto wowcallback
if "%TARGET%"=="pic-bios-contracts" goto worker
if "%TARGET%"=="command-keyboard-shadow" goto worker
if "%TARGET%"=="native-input-contracts" goto inputtests
if "%TARGET%"=="wow-edit-contracts" goto inputtests
if "%TARGET%"=="wow-file-cache" goto inputtests
if "%TARGET%"=="command-initialization" goto worker
if "%TARGET%"=="command-launch" goto worker
if "%TARGET%"=="frontend-library" goto worker
if "%TARGET%"=="worker-diagnostics" goto worker
if "%TARGET%"=="dos-identity-observer" goto worker
if "%TARGET%"=="vm-continuation-observer" goto worker
if "%TARGET%"=="wow-page-cost" if not "%~3"=="" goto worker_existing
if "%TARGET%"=="wow-page-cost" goto worker
if "%TARGET%"=="native-vt-verifier" goto vtverifier
if "%TARGET%"=="guest-tree-copy" goto guest_tree_copy
if "%TARGET%"=="version-negatives" goto nativediagnostics
if "%TARGET%"=="native-diagnostics" goto nativediagnostics
if "%TARGET%"=="frame-codepage" if "%~1"=="x86" goto worker
if "%TARGET%"=="frame-codepage" goto nativediagnostics
for %%I in (dpmi-contracts ccpu-port-privilege dpmi-swint-selected pm-entry-contract) do if "%TARGET%"=="%%I" goto worker
for %%I in (cpu-contracts ccpu-neg64 ccpu-neg64-negative ccpu-leaf ccpu-leaf-negative ccpu-notification ccpu-event-consumers native-int-prefix) do if "%TARGET%"=="%%I" goto worker
if "%TARGET%"=="dem-declarations" goto worker
if "%TARGET%"=="package-identity" goto worker
if "%TARGET%"=="package-rpc-client" goto worker
if "%TARGET%"=="broker-protocol-fixtures" goto worker
if "%TARGET%"=="broker-resource-fixtures" goto worker
if "%TARGET%"=="broker-original-fixtures" goto worker
if "%TARGET%"=="console-contracts" goto worker
for %%T in (host-thread-boundaries ccpu-monitor-boundary ccpu-debug-context) do if "%TARGET%"=="%%T" goto worker
for %%T in (redirector-remote-name redirector-server-enum) do if "%TARGET%"=="%%T" goto worker
if "%TARGET%"=="softpc-contracts" goto worker
if "%TARGET%"=="niddb-no-retry" goto worker
if "%TARGET%"=="ems-rollback" goto worker
if "%TARGET%"=="pit2-gate" goto worker
if "%TARGET%"=="sound-midi" goto worker
if "%TARGET%"=="sound-dma-physical" goto worker
if "%TARGET%"=="netlib-packstr" goto worker
if "%TARGET%"=="vjoy-gameport" goto worker
for %%I in (modesw-guard-1 modesw-guard-2 modesw-guard-1-negative modesw-guard-2-negative) do if "%TARGET%"=="%%I" goto worker
if "%TARGET%"=="video7-packed-painter" goto worker
if "%TARGET%"=="planar-painter" goto worker
if "%TARGET%"=="dem-directory-reset" goto worker
if "%TARGET%"=="wow-callback-abort-ccpu" goto worker
if "%TARGET%"=="ccpu-callback" goto worker
for %%T in (%CONTROL_UNIT_TARGETS%) do if "%TARGET%"=="%%T" goto controls
for %%T in (wow-controls style-notification-research dialog-native-owner-research class-address-research cpd-normalization-research button-focus-research) do if "%TARGET%"=="%%T" goto controls
if "%TARGET%"=="command-redirection" if not "%~3"=="" goto worker_existing
if "%TARGET%"=="command-redirection" goto worker
for %%I in (redirector-providers server-enum-unit) do if "%TARGET%"=="%%I" goto worker
set "FIXTURE_BUILD=%NTVDM_ROOT%\build\.ninja\fixtures-%~1"
cmake "-DFIXTURE_BUILD=%FIXTURE_BUILD%" "-DFIXTURE_TARGET=%TARGET%" -DNTVDM_ARCH=%~1 %SERIAL_OPTION% %MEDIA_OPTION% %REMOTE_OPTION% -P "%NTVDM_ROOT%\tools\build\BuildFixtureGraph.cmake"
exit /b %errorlevel%
:worker
call :product_graph x86
if not "%errorlevel%"=="0" exit /b %errorlevel%
cmake --build "%NTVDM_ROOT%\build\.ninja\msvc-x86-release\worker" --target %TARGET%
exit /b %errorlevel%
:worker_existing
if not exist "%~3\CMakeCache.txt" exit /b 2
cmake --build "%~3" --target %TARGET%
exit /b %errorlevel%
:controls
cmake -S "%NTVDM_ROOT%\tools\build\wow-controls" -B "%NTVDM_ROOT%\build\.ninja\msvc-x86-release\call-boundaries-native" -G Ninja -DCMAKE_BUILD_TYPE=Release -DNTVDM_USE_CCACHE=ON
if errorlevel 1 exit /b %errorlevel%
cmake --build "%NTVDM_ROOT%\build\.ninja\msvc-x86-release\call-boundaries-native" --target %TARGET%
exit /b %errorlevel%
:wowcallback
set "CALLBACK_ROOT=%~3"
if not defined CALLBACK_ROOT set "CALLBACK_ROOT=%NTVDM_ROOT%\build\.ninja\msvc-x86-release\wow32"
if not exist "%CALLBACK_ROOT%\CMakeCache.txt" exit /b 2
cmake --build "%CALLBACK_ROOT%" --target %TARGET%
exit /b %errorlevel%
:inputtests
call :product_graph x86
if not "%errorlevel%"=="0" exit /b %errorlevel%
cmake --build "%NTVDM_ROOT%\build\.ninja\msvc-x86-release\wow32" --target %TARGET%
exit /b %errorlevel%
:guest_tree_copy
cmake "-DFIXTURE_BUILD=%NTVDM_ROOT%\build\.ninja\build-tools" -DFIXTURE_TARGET=guest-tree-copy -P "%NTVDM_ROOT%\tools\build\BuildFixtureGraph.cmake"
exit /b %errorlevel%
:vtverifier
cmake -S "%NTVDM_ROOT%\tools\build\native-family" -B "%NTVDM_ROOT%\build\.ninja\msvc-x64-release\frontend" -G Ninja -DCMAKE_BUILD_TYPE=Release -DNTVDM_COMPONENT=frontend -DNTVDM_USE_CCACHE=ON
if errorlevel 1 exit /b %errorlevel%
cmake --build "%NTVDM_ROOT%\build\.ninja\msvc-x64-release\frontend" --target native-vt-fidelity.exe
exit /b %errorlevel%
:nativediagnostics
call :product_graph x64
if not "%errorlevel%"=="0" exit /b %errorlevel%
if "%TARGET%"=="version-negatives" cmake --build "%NTVDM_ROOT%\build\.ninja\msvc-x64-release\service" --target version-negatives
if "%TARGET%"=="version-negatives" exit /b %errorlevel%
if "%TARGET%"=="frame-codepage" cmake --build "%NTVDM_ROOT%\build\.ninja\msvc-x64-release\frontend" --target frame-codepage
if "%TARGET%"=="frame-codepage" exit /b %errorlevel%
cmake --build "%NTVDM_ROOT%\build\.ninja\msvc-x64-release\frontend" --target native-diagnostics
if errorlevel 1 exit /b %errorlevel%
cmake --build "%NTVDM_ROOT%\build\.ninja\msvc-x64-release\service" --target native-diagnostics
exit /b %errorlevel%
:message_native
call :product_graph %~1 outer
if not "%errorlevel%"=="0" exit /b %errorlevel%
cmake --build "%NTVDM_ROOT%\build\.ninja\msvc-%~1-release" --target %TARGET% --parallel 8
exit /b %errorlevel%
:lifecycle
if not exist "%NTVDM_ROOT%\build\.ninja\msvc-x86-release\wow32\CMakeCache.txt" (
  call "%NTVDM_ROOT%\tools\build.cmd" x86
  if errorlevel 1 exit /b 1
)
set "LIFECYCLE_INPUTS=wow-lifecycle-inputs"
for %%I in (wow-lifecycle-window-procedure wow-lifecycle-window-borrow wow-lifecycle-graph-snapshot wow-lifecycle-standard-class wow-lifecycle-class-procedure wow-lifecycle-native-creation wow-lifecycle-creation-unwind wow-lifecycle-window-reclaim wow-lifecycle-menu-resource wow-lifecycle-original-modal wow-lifecycle-initial-publication wow-lifecycle-dialog-lifecycle wow-lifecycle-terminal-schedule wow-lifecycle-callback-graph wow-lifecycle-hook-graph) do if "%TARGET%"=="%%I" set "LIFECYCLE_INPUTS=wow-lifecycle-real-inputs"
for %%I in (wow-lifecycle-dialog-lifecycle wow-lifecycle-terminal-schedule wow-lifecycle-callback-graph wow-lifecycle-hook-graph) do if "%TARGET%"=="%%I" set "LIFECYCLE_INPUTS=wow-lifecycle-dialog-inputs"
if "%TARGET%"=="wow-lifecycle-window-reclaim" set "LIFECYCLE_INPUTS=wow-lifecycle-reclaim-inputs"
if "%TARGET%"=="wow-lifecycle-process-retirement" set "LIFECYCLE_INPUTS=wow-lifecycle-retirement-inputs"
if "%TARGET%"=="wow-lifecycle-init-notification" set "LIFECYCLE_INPUTS=wow-lifecycle-startup-inputs"
cmake --build "%NTVDM_ROOT%\build\.ninja\msvc-x86-release\worker" --target %LIFECYCLE_INPUTS%
if errorlevel 1 exit /b %errorlevel%
cmake --build "%NTVDM_ROOT%\build\.ninja\msvc-x86-release\wow32" --target %TARGET%
exit /b %errorlevel%

:product_graph
pushd "%NTVDM_ROOT%"
if errorlevel 1 exit /b %errorlevel%
cmake -DPRESET=msvc-%~1-release-ccache -P tools/build/ConfigureProduct.cmake
rem Direct child builds need the parent Ninja regeneration check first.
if "%errorlevel%"=="0" if not "%~2"=="outer" cmake --build --preset msvc-%~1-release-ccache --target build.ninja
set "result=%errorlevel%"
popd
exit /b %result%
