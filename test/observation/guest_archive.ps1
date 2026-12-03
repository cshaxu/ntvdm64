# Shared immutable guest input supply for fixtures; no loose-source fallback.
function Get-VerifiedGuestCommandBanner {
    param([Parameter(Mandatory)][string]$CommandPath,
          [switch]$RequireXp)
    $commandHash=(Get-FileHash -LiteralPath $CommandPath -Algorithm SHA256).Hash
    $manifest=Get-Content -LiteralPath (Join-Path $PSScriptRoot '../../assets/winnt-guest-manifest.json') -Raw | ConvertFrom-Json
    $xpCommand=@($manifest.files | Where-Object path -eq 'WINNT/SYSTEM32/COMMAND.COM')
    if($xpCommand.Count -ne 1){throw 'Guest manifest must declare exactly one COMMAND.COM'}
    if($commandHash -eq $xpCommand[0].sha256){return 'Microsoft(R) Windows DOS'}
    # OpenNT COMMAND.COM in the sealed execution-performance baselines.
    if(!$RequireXp -and $commandHash -eq '908A77AC617C2D741F0AA1B73F73973DCF29ADC91F092E5BCB02173C8C732C43'){
        return 'Microsoft(R) Windows NT DOS'
    }
    throw "Unexpected package COMMAND.COM identity: $CommandPath (SHA256 $commandHash)"
}

function Copy-VerifiedGuestArchiveMembers {
    param([Parameter(Mandatory)][string]$Destination,
          [Parameter(Mandatory)][Collections.IDictionary]$Members)
    $repo=(Resolve-Path "$PSScriptRoot/../..").Path
    $archive=Join-Path $repo 'assets/winnt.zip'
    $manifest=Get-Content "$repo/assets/winnt-guest-manifest.json" -Raw|ConvertFrom-Json
    if((Get-FileHash $archive).Hash -ne $manifest.archive_sha256){throw 'Guest archive hash mismatch'}
    New-Item -ItemType Directory -Force $Destination|Out-Null
    $destinationRoot=(Resolve-Path $Destination).Path
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    $zip=[IO.Compression.ZipFile]::OpenRead($archive)
    try {
        foreach($member in $Members.Keys){
            $row=@(@($manifest.files)+@($manifest.archive_only)|Where-Object path -eq $member)
            $entry=$zip.GetEntry($member)
            if($row.Count -ne 1 -or !$entry){throw "Missing declared guest: $member"}
            $target=[IO.Path]::GetFullPath((Join-Path $destinationRoot $Members[$member]))
            if(!$target.StartsWith($destinationRoot+'\',[StringComparison]::OrdinalIgnoreCase)){throw 'Guest target outside fixture root'}
            New-Item -ItemType Directory -Force ([IO.Path]::GetDirectoryName($target))|Out-Null
            [IO.Compression.ZipFileExtensions]::ExtractToFile($entry,$target,$true)
            $hash=(Get-FileHash $target).Hash
            if($hash -ne $row[0].sha256 -or (Get-Item $target).Length -ne $row[0].bytes){throw "Guest identity mismatch: $member"}
            [pscustomobject]@{source="assets/winnt.zip:$member";target=$Members[$member];path=$target;sha256=$hash}
        }
    } finally {$zip.Dispose()}
}
