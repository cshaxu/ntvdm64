function New-ConsoleWireDiagnosticPackage([string]$Source,[string]$Worker,[string]$Observer,[string]$Reports) {
    $build=(Resolve-Path "$PSScriptRoot/../../build").Path+'\'
    if(!$Source.StartsWith($build,[StringComparison]::OrdinalIgnoreCase) -or
       !$Worker.StartsWith($build,[StringComparison]::OrdinalIgnoreCase) -or
       (Split-Path -Leaf $Worker) -ine 'ntvdm-console-wire-observer.exe'){
        throw 'Require an owned package snapshot and the existing x86 wire observer build'
    }
    $null=Get-IsolatedManifestIdentity $Source
    $diagnostic=Join-Path $Reports 'diagnostic'
    Copy-Item -LiteralPath $Source -Destination $diagnostic -Recurse
    $manifestPath=Join-Path $diagnostic 'product-system32-manifest.json'
    $manifest=Get-Content -LiteralPath $manifestPath -Raw | ConvertFrom-Json
    $replacement=@($manifest | Where-Object Name -eq 'ntvdm.exe')
    if($replacement.Count -ne 1 -or $replacement[0].Machine -ne 332){throw 'Expected one x86 NTVDM'}
    $workerHash=(Get-FileHash -LiteralPath $Worker).Hash
    $originalHash=$replacement[0].Sha256
    if($originalHash -eq $workerHash){throw 'Require a separate wire-observed worker image'}
    $target=Join-Path $diagnostic $replacement[0].RelativePath
    Copy-Item -LiteralPath $Worker -Destination $target -Force
    if((Get-FileHash -LiteralPath $target).Hash -ne $workerHash){throw 'Wire observer copy changed'}
    $replacement[0].Sha256=$workerHash
    $replacement[0].InputSha256=$workerHash
    $manifest | ConvertTo-Json -Compress | Set-Content -LiteralPath $manifestPath -Encoding ascii
    @{diagnosticOnly=$true;source=$Source;productWorker=$originalHash;wireWorker=$workerHash;observer=(Get-FileHash -LiteralPath $Observer).Hash} |
        ConvertTo-Json | Set-Content -LiteralPath (Join-Path $Reports 'diagnostic.json')
    return $diagnostic
}
