param(
    [Parameter(Mandatory)][string]$Pif,
    [Parameter(Mandatory)][string]$BuildRoot
)

$ErrorActionPreference = 'Stop'
$pif = (Resolve-Path -LiteralPath $Pif).Path
$root = [IO.Path]::GetFullPath($BuildRoot)
New-Item -ItemType Directory -Force -Path $root | Out-Null
$fixture = Join-Path $root 'ROOT.PIF'

& $pif create $fixture --title Root --program 'C:\OLD\WIN.COM' --directory 'C:\OLD' --arguments '/S' --config 'C:\OLD\CONFIG.NT' --autoexec 'C:\OLD\AUTOEXEC.NT'
if ($LASTEXITCODE -ne 0) { throw "PIF create failed: $LASTEXITCODE" }
& $pif update $fixture --program 'C:\NEW\WIN.COM' --directory 'C:\NEW' --config 'C:\NEW\CONFIG.NT' --autoexec 'C:\NEW\AUTOEXEC.NT'
if ($LASTEXITCODE -ne 0) { throw "PIF update failed: $LASTEXITCODE" }
$shown = & $pif show $fixture
foreach ($expected in @('PROGRAM=C:\NEW\WIN.COM', 'DIRECTORY=C:\NEW', 'CONFIG=C:\NEW\CONFIG.NT', 'AUTOEXEC=C:\NEW\AUTOEXEC.NT')) {
    if ($shown -notcontains $expected) { throw "Missing updated PIF field: $expected" }
}
$hash=(Get-FileHash $fixture).Hash
$ErrorActionPreference="Continue"
& $pif show $fixture --unknown 2>$null
if(!$LASTEXITCODE -or (Get-FileHash $fixture).Hash -ne $hash){throw 'Invalid show option accepted'}
foreach($invalid in @(@('--progam','bad'),@('--program'),@('--program','one','--program','two'))){
    & $pif update $fixture @invalid 2>$null
    if(!$LASTEXITCODE -or (Get-FileHash $fixture).Hash -ne $hash){throw 'Invalid field options accepted or file changed'}
}
$ErrorActionPreference="Stop"
'PASS PIF explicit field update and invalid-option preservation'
