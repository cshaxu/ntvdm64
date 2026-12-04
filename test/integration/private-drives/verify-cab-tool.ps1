param([string]$Cab='build/.ninja/addon/cab/cab.exe',[Parameter(Mandatory)][string]$Output)
$ErrorActionPreference='Stop'
$tool=(Resolve-Path $Cab).Path
if(Test-Path $Output){throw 'Output must be fresh'}
$out=(New-Item -ItemType Directory $Output).FullName
$inputDir=(New-Item -ItemType Directory "$out/input").FullName
$rng=[Random]::new(2718)
foreach($name in 'alpha.bin','beta.dat','gamma.txt'){
 $bytes=[byte[]]::new(180000);$rng.NextBytes($bytes);[IO.File]::WriteAllBytes("$inputDir/$name",$bytes)
}
[IO.File]::WriteAllText("$out/replacement.txt",'generic replacement, not a Windows component')
function Run([string]$name,[string[]]$arguments,[bool]$pass=$true){
 & $tool @arguments > "$out/$name.log" 2> "$out/$name.err"
 $exit=$LASTEXITCODE;$exit|Set-Content "$out/$name.exit"
 if(($exit -eq 0) -ne $pass){throw "Unexpected $name exit $exit"}
}
function Hash($file){(Get-FileHash $file).Hash}
Run 'pack' @('pack',$inputDir,"$out/packed",'--prefix','sample','--cab-size','65536')
$cabs=@(Get-ChildItem "$out/packed/*.cab")
if($cabs.Count -lt 3){throw 'Did not exercise continuation'}
Run 'list' @('list',"$out/packed/sample01.cab")
Run 'extract' @('extract',"$out/packed/sample01.cab","$out/extracted")
foreach($file in Get-ChildItem $inputDir){if((Hash $file.FullName) -ne (Hash "$out/extracted/files/$($file.Name)")){throw 'Round-trip differs'}}
Run 'repack' @('repack',"$out/packed/sample01.cab","$out/repacked",'--replace','alpha.bin',"$out/replacement.txt",'--replace','gamma.txt',"$out/replacement.txt")
Run 'extract-repacked' @('extract',"$out/repacked/sample01.cab","$out/re-extracted")
foreach($name in 'alpha.bin','gamma.txt'){if((Hash "$out/re-extracted/files/$name") -ne (Hash "$out/replacement.txt")){throw 'Replacement differs'}}
if((Hash "$out/re-extracted/files/beta.dat") -ne (Hash "$inputDir/beta.dat")){throw 'Unrelated member differs'}
Run 'existing-output' @('extract',"$out/packed/sample01.cab","$out/extracted") $false
Run 'missing-member' @('repack',"$out/packed/sample01.cab","$out/missing",'--replace','absent.txt',"$out/replacement.txt") $false
Run 'duplicate-replacement' @('repack',"$out/packed/sample01.cab","$out/duplicate",'--replace','alpha.bin',"$out/replacement.txt",'--replace','alpha.bin',"$out/replacement.txt") $false
Run 'bad-option' @('pack',$inputDir,"$out/bad",'--layout','irrelevant') $false
Run 'bad-capacity' @('pack',$inputDir,"$out/small",'--cab-size','0') $false
Run 'duplicate-output' @('pack',$inputDir,"$out/packed") $false
[IO.File]::WriteAllBytes("$out/invalid.cab",[byte[]](1,2,3,4))
Run 'invalid-cabinet' @('list',"$out/invalid.cab") $false
$nested=(New-Item -ItemType Directory "$out/nested").FullName
New-Item -ItemType Directory "$nested/child"|Out-Null
Run 'nested-directory' @('pack',$nested,"$out/nested-output") $false
$large=(New-Item -ItemType Directory "$out/large").FullName
$stream=[IO.File]::Create("$large/oversize.bin")
try{$stream.SetLength([long]2147483648)}finally{$stream.Dispose()}
try{Run 'oversize-input' @('pack',$large,"$out/oversize-output") $false}
finally{[IO.File]::Delete("$large/oversize.bin")}
foreach($file in Get-ChildItem $inputDir){if((Hash $file.FullName) -ne (Hash "$out/extracted/files/$($file.Name)")){throw 'Original input changed'}}
@{passed=$true;cabinets=$cabs.Count;toolSha256=(Hash $tool);scope='Generic non-Windows pack, continuation, list, extract, multiple replacements, unchanged members and CLI refusal'}|ConvertTo-Json|Set-Content "$out/result.json"
'PASS generic Cabinet operations'
