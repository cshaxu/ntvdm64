# Standalone x64 research graph only. Link the real A object into its SDK test.
set(units
    src/lib-win32/whp/machine.c
    src/ntvdm-exe/cpu/clock.c
    src/ntvdm-exe/cpu/engine.c
    src/ntvdm-exe/cpu/state.c
    src/ntvdm-exe/cpu/video.c)
list(JOIN units "\n" sources)
file(WRITE build/p34/dual.txt "${sources}\n")
if(TEST_MACHINE)
    execute_process(COMMAND cl /nologo /MT /std:c11 /Isrc /Fobuild/p34/machine_test.obj
        /Febuild/p34/machine_test.exe test/lib-win32/whp/machine_test.c
        build/.ninja/p34/dual_machine.obj WinHvPlatform.lib WinHvEmulation.lib
        COMMAND_ERROR_IS_FATAL ANY)
    execute_process(COMMAND build/p34/machine_test.exe COMMAND_ERROR_IS_FATAL ANY)
endif()
