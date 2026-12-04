param(
    [Parameter(Mandatory=$true)][string]$Executable,
    [Parameter(Mandatory=$true)][string]$LogDirectory
)
$ErrorActionPreference='Stop'
$Executable=(Resolve-Path -LiteralPath $Executable).Path
New-Item -ItemType Directory -Force -Path $LogDirectory | Out-Null
$LogDirectory=(Resolve-Path -LiteralPath $LogDirectory).Path
$groups=@{
    controls=@('present','module','EnterReaderModeHelper','NtUserHideCursorNoCapture',
      'GdiGetCharDimensions','QueryFontAssocStatus','GdiGetCodePage','GdiValidateHandle',
      'GetTextFaceAliasW','GetCharWidthInfo','SetLayoutWidth','PolyPatBlt',
      'NtUserSetSystemTimer','NtUserKillSystemTimer','NtUserGetCPD','NtUserSetWindowState',
      'NtUserClearWindowState','NtUserAlterWindowStyle','NtUserFillWindow',
      'NtUserGetControlColor','NtUserDefSetText')
    dialog=@('present','module','NtUserCreateWindowEx','NtUserZapActiveAndFocus',
      'NtUserSetThreadState','NtUserSetDialogSystemMenu','NtUserQueryWindow','NtUserGetThreadState')
}
$count=0
foreach($family in @('controls','dialog')) {
    foreach($missing in $groups[$family]) {
        $prefix=Join-Path $LogDirectory "$family-$missing"
        $p=Start-Process -FilePath $Executable -ArgumentList @($family,$missing) -WindowStyle Hidden `
          -RedirectStandardOutput "$prefix.txt" -RedirectStandardError "$prefix.err.txt" -PassThru
        $p.WaitForExit()
        $p.ExitCode | Set-Content "$prefix.exit.txt"
        if($p.ExitCode -ne 0) { throw "Resolver case failed: $family/$missing exit=$($p.ExitCode)" }
        $count++
    }
}
"native-resolution cases=$count failures=0"
