param([Parameter(Mandatory)][string]$Marker,[Parameter(Mandatory)][string]$Output)
$ErrorActionPreference='Stop'
$deadline=[DateTime]::UtcNow.AddSeconds(150)
while(!(Test-Path -LiteralPath $Marker)) {
 if([DateTime]::UtcNow -gt $deadline){throw 'Guest audio-start marker timed out'}
 Start-Sleep -Milliseconds 100
}
$observer='O:\assets\win95-launch-investigation-20261129\audio-frequency-observer.exe'
$p=Start-Process -FilePath $observer -ArgumentList @("$Output\audio-ready.txt") -RedirectStandardOutput "$Output\audio-loopback.txt" -RedirectStandardError "$Output\audio-loopback.err" -WindowStyle Hidden -PassThru
@{pid=$p.Id;started=$p.StartTime.ToUniversalTime().ToString('o')}|ConvertTo-Json|Set-Content "$Output\audio-loopback-process.json"
if(!$p.WaitForExit(70000)){ $p.Kill();$p.WaitForExit();throw 'Audio observer timed out' }
$p.WaitForExit(); $p.ExitCode|Set-Content "$Output\audio-loopback-exit.txt"
if($p.ExitCode){throw 'Expected tones were not observed'}
