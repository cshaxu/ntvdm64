param([string]$InputFile,[string]$OutputFile)
$ErrorActionPreference='Stop'
$clock=[Diagnostics.Stopwatch]::StartNew();$seen=0;$readErrors=0
try {
 while($clock.ElapsedMilliseconds -lt 240000 -and $seen -lt 40) {
  if(Test-Path -LiteralPath $InputFile) {
   try {
    $stream=[IO.File]::Open($InputFile,[IO.FileMode]::Open,[IO.FileAccess]::Read,([IO.FileShare]::ReadWrite -bor [IO.FileShare]::Delete))
    try {$memory=[IO.MemoryStream]::new();$stream.CopyTo($memory);$bytes=$memory.ToArray();$memory.Dispose()} finally {$stream.Dispose()}
   } catch {$readErrors++;Start-Sleep -Milliseconds 25;continue}
   $available=[Math]::Floor($bytes.Length/20)
   $observed=$clock.ElapsedMilliseconds
   while($seen -lt $available) {
    $at=$seen*20
    if([Text.Encoding]::ASCII.GetString($bytes,$at,4) -ne 'SND2'){throw 'Invalid record signature'}
    [ordered]@{index=$seen;round=[BitConverter]::ToUInt16($bytes,$at+4);phase=[BitConverter]::ToUInt16($bytes,$at+6);mciError=[BitConverter]::ToUInt32($bytes,$at+8);guestBegin=[BitConverter]::ToUInt32($bytes,$at+12);guestEnd=[BitConverter]::ToUInt32($bytes,$at+16);hostObservedMs=$observed;hostTickMs=[Environment]::TickCount64;utc=[DateTime]::UtcNow.ToString('o')} | ConvertTo-Json -Compress | Add-Content -LiteralPath $OutputFile -Encoding utf8
    $seen++
   }
  }
  Start-Sleep -Milliseconds 25
 }
} finally {@{records=$seen;readErrors=$readErrors;elapsedMs=$clock.ElapsedMilliseconds}|ConvertTo-Json|Set-Content "$OutputFile.result.json"}
if($seen -ne 40){exit 1}
