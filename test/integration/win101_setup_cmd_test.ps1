param(
    [Parameter(Mandatory)][string]$ToolRoot,
    [Parameter(Mandatory)][string]$BuildRoot,
    [ValidateSet('101','203')][string]$Version = '101'
)
$ErrorActionPreference = 'Stop'
if ($PSVersionTable.PSVersion.Major -ge 7) { $PSNativeCommandArgumentPassing = 'Standard' }
$ToolRoot = (Resolve-Path -LiteralPath $ToolRoot).Path
New-Item -ItemType Directory -Force -Path $BuildRoot | Out-Null
$BuildRoot = (Resolve-Path -LiteralPath $BuildRoot).Path
if ((Join-Path $BuildRoot 'm\PATCH\TEMP\CONFIG.NT').Length -gt 63) {
    throw 'BuildRoot is too long for the historical 63-character PIF CONFIG field; use a short physical path.'
}
$repo = (Resolve-Path (Join-Path $PSScriptRoot '../..')).Path
$release = [IO.Path]::GetFullPath((Join-Path $ToolRoot '../../assets/release'))
$displayVersion = if($Version -eq '101'){'1.01'}else{'2.03'}
$winBin = if($Version -eq '101'){'WIN100'}else{'WIN200'}
foreach ($name in @('PIF.EXE','HASH.EXE','MOUSE.DRV','SETVER.EXE')) {
    if (Test-Path -LiteralPath (Join-Path $ToolRoot $name)) {
        throw "Win1.01 tool directory must not duplicate released $name"
    }
}

$closePif=Join-Path $BuildRoot 'close-on-exit.pif'
& (Join-Path $release 'PIF.EXE') create $closePif --title 'close receipt' --program 'SETUP.EXE' --directory $BuildRoot --arguments '' --config 'CONFIG.NT' --autoexec 'AUTOEXEC.NT' --close-on-exit
if ($LASTEXITCODE -ne 0) { throw 'PIF.EXE could not create a CloseOnExit PIF' }
$closeView=& (Join-Path $release 'PIF.EXE') show $closePif
if ($LASTEXITCODE -ne 0 -or $closeView -notcontains 'STANDARD.MS_FLAGS=0x10' -or $closeView -notcontains 'STANDARD.CLOSE_ON_EXIT=YES') {
    throw 'PIF.EXE did not encode the explicit CloseOnExit PIF contract'
}

function New-Media([string]$Name) {
    $media = Join-Path $BuildRoot $Name
    New-Item -ItemType Directory -Force -Path $media | Out-Null
    $required = if($Version -eq '101'){@('SETUP.EXE','SETUP.LBL','KERNEL.EXE','USER.EXE','GDI.EXE','DISK1','DISK2','DISK3','DISK4','DISK5','MOUSE.DRV')}else{@('SETUP.EXE','SETUP.INF','KERNEL.EXE','USER.EXE','GDI.EXE','MOUSE.DRV')}
    foreach ($name in $required) {
        [IO.File]::WriteAllBytes((Join-Path $media $name), [Text.Encoding]::ASCII.GetBytes($name))
    }
    return $media
}

function Invoke-Apply([string]$Media, [int]$ExpectedExit = 0) {
    $input = Join-Path $BuildRoot ('apply-' + [IO.Path]::GetFileName($Media) + '.txt')
    [IO.File]::WriteAllText($input, "$Media`r`n`r`n", [Text.Encoding]::ASCII)
    $command = '(type "{0}" & echo.) | call "{1}"' -f $input,(Join-Path $ToolRoot 'APPLY.CMD')
    $stdout = Join-Path $BuildRoot ('apply-' + [IO.Path]::GetFileName($Media) + '.out')
    $stderr = Join-Path $BuildRoot ('apply-' + [IO.Path]::GetFileName($Media) + '.err')
    $process = Start-Process -FilePath cmd.exe -WindowStyle Hidden -ArgumentList @('/d','/c',$command) -RedirectStandardOutput $stdout -RedirectStandardError $stderr -Wait -PassThru
    if ($process.ExitCode -ne $ExpectedExit) {
        throw "APPLY.CMD returned $($process.ExitCode), expected $ExpectedExit`n$((Get-Content -LiteralPath $stdout -Raw))$((Get-Content -LiteralPath $stderr -Raw))"
    }
    return (Get-Content -LiteralPath $stdout -Raw)
}

function Invoke-Setup([string]$Media, [string]$Install, [int]$ExitCode) {
    $bin = Join-Path $BuildRoot ('bin-' + [IO.Path]::GetFileName($Media))
    New-Item -ItemType Directory -Force -Path $bin | Out-Null
    $fake = Join-Path $bin 'run16.cmd'
    $body = @"
@echo off
if /i "%~x1"==".EXE" (
 if /i not "%~nx1"=="SETVER.EXE" exit /b 94
 if /i not "%~3"=="$winBin.BIN" exit /b 95
 if not "%~4"=="$(if($Version -eq '101'){'3.30'}else{'3.20'})" exit /b 96
 echo SETVER-CONFIGURED>"$Install\setver-command.txt"
 exit /b 0
)
if not exist "%~1" exit /b 91
if not exist "%~dp1CONFIG.NT" exit /b 93
findstr /r /i /c:"^[ ]*dosonly[ ]*$" "%~dp1CONFIG.NT" >nul && exit /b 92
if not "$ExitCode"=="0" exit /b $ExitCode
mkdir "$Install" >nul 2>nul
for %%F in (WIN.COM $winBin.BIN $winBin.OVL SETUP.EXE) do type nul > "$Install\%%F"
exit /b 0
"@
    [IO.File]::WriteAllText($fake, $body, [Text.Encoding]::ASCII)
    $input = Join-Path $BuildRoot ('setup-' + [IO.Path]::GetFileName($Media) + '.txt')
    $answer = if ($ExitCode -eq 0) { $Install } else { '' }
    [IO.File]::WriteAllText($input, "$answer`r`n`r`n", [Text.Encoding]::ASCII)
    $oldPath = $env:PATH; $oldRun16 = $env:RUN16; $oldInstall = $env:WIN101_TEST_INSTALL; $oldExit = $env:WIN101_TEST_EXIT
    try {
        $env:PATH = "$bin;$oldPath"; $env:RUN16 = $fake; $env:WIN101_TEST_INSTALL = $Install; $env:WIN101_TEST_EXIT = "$ExitCode"
        $stdout = Join-Path $BuildRoot ('setup-' + [IO.Path]::GetFileName($Media) + '.out')
        $stderr = Join-Path $BuildRoot ('setup-' + [IO.Path]::GetFileName($Media) + '.err')
        # SETUP.CMD uses internal batch subroutines.  A pipe runs CMD's left
        # and right sides in separate command contexts, which makes CALL :label
        # unreliable; standard-input redirection preserves the batch context.
        $command = 'call "{0}" < "{1}"' -f (Join-Path $Media 'PATCH\SETUP.CMD'),$input
        $process = Start-Process -FilePath cmd.exe -WindowStyle Hidden -ArgumentList @('/d','/c',$command) -RedirectStandardOutput $stdout -RedirectStandardError $stderr -Wait -PassThru
        if ($process.ExitCode -ne $ExitCode) {
            throw "SETUP.CMD returned $($process.ExitCode), expected $ExitCode`n$((Get-Content -LiteralPath $stdout -Raw))$((Get-Content -LiteralPath $stderr -Raw))"
        }
    } finally {
        $env:PATH = $oldPath; $env:RUN16 = $oldRun16; $env:WIN101_TEST_INSTALL = $oldInstall; $env:WIN101_TEST_EXIT = $oldExit
    }
}

function Invoke-Unapply([string]$Media, [int]$ExpectedExit = 0) {
    $input = Join-Path $BuildRoot ('unapply-' + [IO.Path]::GetFileName($Media) + '.txt')
    [IO.File]::WriteAllText($input, "$Media`r`n`r`n", [Text.Encoding]::ASCII)
    $stdout = Join-Path $BuildRoot ('unapply-' + [IO.Path]::GetFileName($Media) + '.out')
    $stderr = Join-Path $BuildRoot ('unapply-' + [IO.Path]::GetFileName($Media) + '.err')
    $command = '(type "{0}" & echo.) | call "{1}"' -f $input,(Join-Path $ToolRoot 'UNAPPLY.CMD')
    $process = Start-Process -FilePath cmd.exe -WindowStyle Hidden -ArgumentList @('/d','/c',$command) -RedirectStandardOutput $stdout -RedirectStandardError $stderr -Wait -PassThru
    if ($process.ExitCode -ne $ExpectedExit) {
        throw "UNAPPLY.CMD returned $($process.ExitCode), expected $ExpectedExit`n$((Get-Content -LiteralPath $stdout -Raw))$((Get-Content -LiteralPath $stderr -Raw))"
    }
    return (Get-Content -LiteralPath $stdout -Raw)
}

$media = New-Media 'm'
$install = Join-Path $BuildRoot 'i'
$originalMouse = (Get-FileHash -LiteralPath (Join-Path $media 'MOUSE.DRV')).Hash
$applyOutput = Invoke-Apply $media
foreach ($expected in @(
    "Replace: MOUSE.DRV => $media",
    "New: SETUP.CMD => $media\PATCH",
    "New: SETVER.EXE => $media\PATCH",
    "New: PIF.EXE => $media\PATCH",
    "New: HASH.EXE => $media\PATCH")) {
    if (!$applyOutput.Contains($expected)) { throw "APPLY action report missing: $expected" }
}
$patch = Join-Path $media 'PATCH'
foreach ($name in @('SETUP.CMD','WIN.CMD','PIF.EXE','HASH.EXE','SETVER.EXE')) {
    if (!(Test-Path -LiteralPath (Join-Path $patch $name) -PathType Leaf)) { throw "PATCH missing $name" }
}
if ((Get-ChildItem -LiteralPath $patch -Force -File | Select-Object -ExpandProperty Name | Sort-Object) -join ',' -ne 'HASH.EXE,PIF.EXE,SETUP.CMD,SETVER.EXE,WIN.CMD') {
    throw 'media PATCH did not contain exactly the declared helpers'
}
if ((Get-FileHash -LiteralPath (Join-Path $media 'MOUSE.DRV')).Hash -ne (Get-FileHash -LiteralPath (Join-Path $release 'MOUSE.DRV')).Hash) {
    throw 'media root did not receive the released replacement mouse driver'
}
if ((Get-FileHash -LiteralPath (Join-Path $media 'MOUSE.DRV.BAK')).Hash -ne $originalMouse) {
    throw 'media MOUSE.DRV.BAK did not preserve the original driver bytes'
}
Invoke-Apply $media
if ((Get-FileHash -LiteralPath (Join-Path $media 'MOUSE.DRV.BAK')).Hash -ne $originalMouse) {
    throw 'repeat apply changed the preserved original driver'
}
foreach ($name in @('configure-launch.ps1','run-setup.ps1','win.cmd.template','WIN31-TEMPLATE.PIF','addon-files.json','TEMP','MOUSE.DRV','README.TXT')) {
    if (Test-Path -LiteralPath (Join-Path $patch $name)) { throw "PATCH retained forbidden $name" }
}
Invoke-Setup $media $install 0
if(!(Test-Path "$install/setver-command.txt")){throw 'SETVER command was not executed'}
if (Test-Path -LiteralPath (Join-Path $patch 'TEMP')) { throw 'successful SETUP.CMD retained TEMP' }
if ((Get-ChildItem -LiteralPath $patch -Force -File | Select-Object -ExpandProperty Name | Sort-Object) -join ',' -ne 'HASH.EXE,PIF.EXE,SETUP.CMD,SETVER.EXE,WIN.CMD') {
    throw 'successful SETUP.CMD retained non-helper media PATCH state'
}
foreach ($name in @("WIN$Version.PIF",'CONFIG.NT','AUTOEXEC.NT','WIN.CMD','PIF.EXE','SETVER.EXE')) {
    if (!(Test-Path -LiteralPath (Join-Path $install "PATCH\$name") -PathType Leaf)) { throw "installed PATCH missing $name" }
}
foreach ($name in @('WIN.PIF','CONFIG.NT','AUTOEXEC.NT')) {
    if (!(Test-Path -LiteralPath (Join-Path $install $name) -PathType Leaf)) { throw "installed root missing $name" }
}
foreach ($name in @('PATCH\CONFIG.NT','CONFIG.NT')) {
    $config = Get-Content -LiteralPath (Join-Path $install $name) -Raw
    if ($config -match '(?im)^\s*dosonly\s*$') { throw "Installed profile unexpectedly enables DOSONLY: $name" }
    if ($config -notmatch '(?im)^\s*device=.*SETVER\.EXE\s*$') { throw "Installed profile lost SETVER: $name" }
}
$installedPif=& (Join-Path $release 'PIF.EXE') show (Join-Path $install "PATCH\WIN$Version.PIF")
if ($LASTEXITCODE -ne 0 -or $installedPif -notcontains 'STANDARD.CLOSE_ON_EXIT=YES') {
    throw 'installed Windows launch PIF must be valid and CloseOnExit'
}
if ((Get-Content -LiteralPath (Join-Path $install 'PATCH\WIN.CMD') -Raw) -notmatch '(?im)^call "%RUN16%" ') {
    throw 'installed WIN.CMD does not resolve run16 through PATH'
}
$winCmd = Get-Content -LiteralPath (Join-Path $install 'PATCH\WIN.CMD') -Raw
if ($winCmd -notmatch '(?im)^set "TEMP=%PATCH%TEMP"' -or $winCmd -match '(?i)SystemRoot%\\Temp') {
    throw 'Installed launcher must use its own TEMP directory, not the host Windows directory'
}
# A native, single-file hash tool stands in for run16.exe: it verifies that the
# selected PIF exists and exits without launching guest code. This checks CMD
# option/profile generation, not Windows execution or DOSONLY scheduling.
$launchBin=Join-Path $BuildRoot 'launch-bin'
New-Item -ItemType Directory $launchBin|Out-Null
Copy-Item (Join-Path $release 'HASH.EXE') "$launchBin/run16.exe"
$savedPath=$env:PATH
try {
 $env:PATH="$launchBin;$env:SystemRoot\System32"
 foreach($choice in @('', '0', '1', '0')) {
  [IO.File]::WriteAllText("$BuildRoot/launch-input.txt","$choice`r`n",[Text.Encoding]::ASCII)
  $command='call "{0}" < "{1}"' -f "$install\PATCH\WIN.CMD","$BuildRoot\launch-input.txt"
  $process=Start-Process -FilePath cmd.exe -WindowStyle Hidden -ArgumentList @('/d','/c',$command) -RedirectStandardOutput "$BuildRoot/launch.out" -RedirectStandardError "$BuildRoot/launch.err" -Wait -PassThru
  if($process.ExitCode){throw "Installed launcher rejected a valid choice: $((Get-Content $BuildRoot/launch.err -Raw))"}
  $config=Get-Content "$install/PATCH/CONFIG.NT" -Raw
  if(($config -match '(?im)^dosonly\s*$') -ne ($choice -eq '1')){throw 'Generated DOSONLY selection differs'}
  if($config -notmatch '(?im)^device=.*SETVER\.EXE\s*$' -or $config -match '(?i)\.386'){throw 'Real-mode profile driver contract differs'}
  $view=& "$release/PIF.EXE" show "$install/PATCH/WIN.PIF"
  if($LASTEXITCODE -or $view -notcontains "PROGRAM=$install\WIN.COM"){throw 'Generated WIN.PIF target differs'}
  if(Test-Path "$install/PATCH/WINCFG"){throw 'Installed launcher retained staging'}
 }
 $beforeInvalid=(Get-FileHash "$install/PATCH/WIN.PIF").Hash
 [IO.File]::WriteAllText("$BuildRoot/launch-input.txt","9`r`n",[Text.Encoding]::ASCII)
 $command='call "{0}" < "{1}"' -f "$install\PATCH\WIN.CMD","$BuildRoot\launch-input.txt"
 $process=Start-Process -FilePath cmd.exe -WindowStyle Hidden -ArgumentList @('/d','/c',$command) -RedirectStandardOutput "$BuildRoot/launch.out" -RedirectStandardError "$BuildRoot/launch.err" -Wait -PassThru
 if($process.ExitCode -ne 4 -or (Get-FileHash "$install/PATCH/WIN.PIF").Hash -ne $beforeInvalid){throw 'Invalid choice changed the launch profile'}
} finally {$env:PATH=$savedPath}
[IO.File]::WriteAllText((Join-Path $patch 'KEEP.TXT'), 'owner content', [Text.Encoding]::ASCII)
New-Item -ItemType Directory "$patch/TEMP" -Force|Out-Null
[IO.File]::WriteAllText("$patch/TEMP/KEEP.TXT", 'nested owner', [Text.Encoding]::ASCII)
$unapplyOutput = Invoke-Unapply $media
if (!$unapplyOutput.Contains("Windows $displayVersion media restored.")) { throw 'UNAPPLY completion missing' }
if ((Get-FileHash -LiteralPath (Join-Path $media 'MOUSE.DRV')).Hash -ne $originalMouse) {
    throw 'UNAPPLY.CMD did not restore the original root driver bytes'
}
if (Test-Path -LiteralPath (Join-Path $media 'MOUSE.DRV.BAK')) { throw 'UNAPPLY.CMD retained a consumed root backup' }
foreach ($name in @('SETUP.CMD','PIF.EXE','HASH.EXE','SETVER.EXE')) {
    if (Test-Path -LiteralPath (Join-Path $patch $name)) { throw "UNAPPLY.CMD retained helper $name" }
}
if((Get-Content "$patch/KEEP.TXT" -Raw) -cne 'owner content' -or
   (Get-Content "$patch/TEMP/KEEP.TXT" -Raw) -cne 'nested owner'){throw 'UNAPPLY removed owner content'}
Invoke-Unapply $media 2
if((Get-FileHash "$media/MOUSE.DRV").Hash -ne $originalMouse -or
   (Get-Content "$patch/TEMP/KEEP.TXT" -Raw) -cne 'nested owner'){throw 'Repeated UNAPPLY changed restored media'}
# APPLY permits an existing PATCH; use a separate media fixture so exact-helper checks above stay meaningful.
$preexisting=New-Media 'p'
New-Item -ItemType Directory "$preexisting/PATCH"|Out-Null
[IO.File]::WriteAllText("$preexisting/PATCH/KEEP.TXT",'preexisting owner')
Invoke-Apply $preexisting
Invoke-Unapply $preexisting
if((Get-Content "$preexisting/PATCH/KEEP.TXT" -Raw) -cne 'preexisting owner'){throw 'Existing PATCH owner file lost'}

$failedMedia = New-Media 'f'
Invoke-Apply $failedMedia
Invoke-Setup $failedMedia (Join-Path $BuildRoot 'n') 37
if (Test-Path -LiteralPath (Join-Path $failedMedia 'PATCH\TEMP')) { throw 'failed SETUP.CMD retained TEMP' }
if (Test-Path -LiteralPath (Join-Path $failedMedia 'PATCH\setup-result.txt')) { throw 'failed SETUP.CMD retained non-helper result state' }
$conflictingMedia = New-Media 'c'
[IO.File]::WriteAllBytes((Join-Path $conflictingMedia 'MOUSE.DRV.BAK'), [Text.Encoding]::ASCII.GetBytes('unrecognised backup'))
$beforeConflict = (Get-FileHash -LiteralPath (Join-Path $conflictingMedia 'MOUSE.DRV')).Hash
Invoke-Apply $conflictingMedia 5
if ((Get-FileHash -LiteralPath (Join-Path $conflictingMedia 'MOUSE.DRV')).Hash -ne $beforeConflict) {
    throw 'conflicting backup failure overwrote the original media driver'
}
"PASS Win$displayVersion APPLY/UNAPPLY/SETUP CMD orchestration, generated profile, recovery, and cleanup"
