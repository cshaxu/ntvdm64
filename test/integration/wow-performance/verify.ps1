param([Parameter(Mandatory)][string]$PackageRoot,[Parameter(Mandatory)][string]$BuildRoot,[string]$Observer,[string]$Tag="acceptance")
$ErrorActionPreference='Stop'
$BuildRoot=[IO.Path]::GetFullPath($BuildRoot)
$rows=@()
foreach($case in @('sol','custom','scores')) {
 $out=Join-Path $BuildRoot "acceptance-$case-$Tag"
 if(Test-Path $out){throw "Use a new Tag; output already exists: $out"}
 & pwsh -NoProfile -File "$PSScriptRoot/run-case.ps1" -Case $case -Tag $Tag -Visible -PackageRoot $PackageRoot -BuildRoot $BuildRoot -Observer $Observer
 $code=$LASTEXITCODE
 $rows+=@{case=$case;exit=$code;output=$out}
 [IO.File]::WriteAllText("$BuildRoot/runs-$Tag.json",($rows|ConvertTo-Json -Depth 4),[Text.UTF8Encoding]::new($false))
 if($code){throw "Flow failed: $case"}
}