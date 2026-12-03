@echo off
echo WOWBEGIN:@CASE@>@TRACE@
@RUN16@ @WINMINE@
if errorlevel 1 goto fail
echo WOWSTARTED:@CASE@>>@TRACE@
@N64@ @TRACE@ FINAL:@CASE@ 19
goto end
:fail
echo FAILED:@CASE@>>@TRACE@
:end
