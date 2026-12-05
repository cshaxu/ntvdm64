param([Parameter(Mandatory)][string]$Prepared,
      [Parameter(Mandatory)][string]$Cab,
      [Parameter(Mandatory)][string]$Mouse,
      [Parameter(Mandatory)][string]$Command,
      [Parameter(Mandatory)][string]$Output,
      [string]$Source)
$ErrorActionPreference='Stop'
$preparedRoot=(Resolve-Path -LiteralPath $Prepared).Path
$tool=(Resolve-Path -LiteralPath $Cab).Path
$mousePath=(Resolve-Path -LiteralPath $Mouse).Path
if(Test-Path -LiteralPath $Output){throw 'Verification output must be new'}
$out=(New-Item -ItemType Directory -Path $Output).FullName
function Hash([string]$Path){(Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash}
$records=@()
foreach($group in @(@('mini','MINI.CAB','mouse.drv'),
                    @('main','WIN95_03.CAB','mouse.drv'),
                    @('precopy','PRECOPY1.CAB','layout.inf'))){
    $name,$first,$replacement=$group
    & $tool extract "$preparedRoot/$name/$first" "$out/$name" > "$out/$name.log" 2> "$out/$name.err"
    if($LASTEXITCODE){throw "Cannot extract prepared $name chain: $LASTEXITCODE"}
    $originals=@(Get-ChildItem -LiteralPath "$preparedRoot/$name/files" -File)
    $actual=@(Get-ChildItem -LiteralPath "$out/$name/files" -File)
    if($actual.Count -ne $originals.Count){throw "Member count changed: $name"}
    foreach($file in $originals){
        $expected=$file.FullName
        $isCommand=($name -eq 'precopy' -and $file.Name -ieq 'command.com')
        if($isCommand){$expected=(Resolve-Path $Command).Path}
        elseif($file.Name -ieq $replacement){
            $expected=if($name -eq 'precopy'){"$preparedRoot/main/layout.inf"}else{$mousePath}
        }
        $candidate=Join-Path "$out/$name/files" $file.Name
        $sha=Hash $candidate
        if($sha -ne (Hash $expected)){throw "Member identity changed: $name/$($file.Name)"}
        $records+=@{set=$name;member=$file.Name;sha256=$sha;replaced=($isCommand -or $file.Name -ieq $replacement)}
    }
}
$cabinets=@()
if($Source){
 function U16($b,$i){[BitConverter]::ToUInt16($b,$i)}
 function U32($b,$i){[BitConverter]::ToUInt32($b,$i)}
 function FolderTable($b){
  $at=36;$flags=U16 $b 30
  if($flags -band 4){throw 'Reserved cabinet header'}
  foreach($bit in 1,2){if($flags -band $bit){1..2|ForEach-Object {while($b[$at]){$at++};$at++}}}
  return $at
 }
 function Digest($b,$at,$length){
  $sha=[Security.Cryptography.SHA256]::Create()
  try{[Convert]::ToBase64String($sha.ComputeHash($b,[int]$at,[int]$length))}finally{$sha.Dispose()}
 }
 foreach($group in 'mini','main','precopy'){
  foreach($file in Get-ChildItem "$preparedRoot/$group/*.CAB"){
   $old=[IO.File]::ReadAllBytes((Join-Path (Resolve-Path $Source) $file.Name))
   $new=[IO.File]::ReadAllBytes($file.FullName)
   $changed=(Digest $old 0 $old.Length) -ne (Digest $new 0 $new.Length)
   if($changed){
    $n=U16 $old 26;$ot=FolderTable $old;$nt=FolderTable $new
    if((U16 $new 26) -ne $n+1 -or (U16 $new 28) -ne (U16 $old 28)){throw 'Unexpected folder/member count'}
    if((Digest $old 30 ($ot-30)) -ne (Digest $new 30 ($nt-30))){throw 'Cabinet linkage changed'}
    $insert=if((U16 $old 30) -band 2){$n-1}else{$n}
    for($i=0;$i -lt $n;$i++){
     $a=$ot+8*$i;$b=$nt+8*($i+[int]($i -ge $insert))
     if((Digest $old ($a+4) 4) -ne (Digest $new ($b+4) 4)){throw 'Original compression metadata changed'}
     $start=U32 $old $a;$end=$start
     for($j=0;$j -lt (U16 $old ($a+4));$j++){$end+=8+(U16 $old ($end+4))}
     if((Digest $old $start ($end-$start)) -ne (Digest $new (U32 $new $b) ($end-$start))){throw 'Original compressed bytes changed'}
    }
   }
   $cabinets+=@{name=$file.Name;changed=$changed;originalCompressedBytesPreserved=$true}
  }
 }
 $changedNames=@($cabinets|Where-Object changed|ForEach-Object name|Sort-Object)
 if(($changedNames -join ',') -ne 'MINI1.CAB,PRECOPY1.CAB,PRECOPY2.CAB,WIN95_10.CAB'){throw 'Unexpected changed cabinet set'}
 if($cabinets.Count -ne 29){throw 'Unexpected total cabinet set'}
}
@{passed=$true;cabinets=$cabinets;members=$records;scope='Native FDI extraction and every member identity; guest installation is separately required'} |
    ConvertTo-Json -Depth 5 | Set-Content -LiteralPath "$out/result.json" -Encoding utf8
