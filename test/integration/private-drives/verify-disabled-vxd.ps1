param([Parameter(Mandatory)][string]$Output)
$ErrorActionPreference='Stop'
$repo=(Resolve-Path "$PSScriptRoot/../../..").Path
if(Test-Path $Output){throw 'Output must be new'}
$out=(New-Item -ItemType Directory $Output).FullName
# Execute the runner's actual control block, without starting its guest VM.
$tokens=$null;$errors=$null
$ast=[Management.Automation.Language.Parser]::ParseFile("$PSScriptRoot/run-setup-stage2.ps1",[ref]$tokens,[ref]$errors)
if($errors.Count){throw 'Runner parse failed'}
$loops=@($ast.FindAll({param($node)
 $node -is [Management.Automation.Language.ForEachStatementAst] -and
 $node.Variable.VariablePath.UserPath -eq 'disabled'
},$true))
if($loops.Count -ne 1){throw 'Expected one DisabledVxd control block'}
$control=[scriptblock]::Create($loops[0].Extent.Text)
$results=@()
foreach($case in 'direct','profile','multiple','missing-setting','duplicate-setting','invalid-name'){
 $c=(New-Item -ItemType Directory "$out/$case").FullName
 $patch=(New-Item -ItemType Directory "$c/WINDOWS/PATCH").FullName
 Copy-Item "$repo/tools/win95-setup/WIN.CMD" "$patch/WIN.CMD"
 Copy-Item "$repo/tools/common/drvcfg.cmd" "$patch/DRVCFG.CMD"
 Copy-Item "$repo/assets/release/INI.EXE" "$patch/INI.EXE"
 [IO.File]::WriteAllText("$patch/ROOT.DOS",'C:\WINDOWS')
 # --install only uses INI.EXE/DRVCFG; other files satisfy presence checks.
 foreach($name in 'PIF.EXE','KRNLEXEC.SYS','compat95.sys','INSIGNIA.386','NTVDM64.386','rmmcmp95.386','ioscmp95.386','pdbcmp95.386','lfncmp95.386','LFNCMP95.DLL'){
  [IO.File]::WriteAllText("$patch/$name",'not executable')
 }
 [IO.File]::WriteAllText("$c/WINDOWS/WIN.COM",'not executable')
 [IO.File]::WriteAllText("$c/WINDOWS/SYSTEM.INI","[386Enh]`r`ndevice=C:\WINDOWS\PATCH\lfncmp95.386`r`ndevice=C:\WINDOWS\PATCH\ioscmp95.386`r`ndevice=KEEP.386`r`n")
 $PackageProfile=$case -ne 'direct'
 $DisabledVxd=@('LFNCMP95.386') # Mixed case must match the real launcher.
 if($case -eq 'multiple'){$DisabledVxd+='ioscmp95.386'}
 if($case -eq 'invalid-name'){$DisabledVxd=@('../bad.386')}
 $before=[IO.File]::ReadAllText("$patch/WIN.CMD")
 if($case -eq 'missing-setting'){$before=$before.Replace('on=lfncmp95.386','off=lfncmp95.386')}
 if($case -eq 'duplicate-setting'){$before=$before.Replace('on=lfncmp95.386','on=lfncmp95.386;on=lfncmp95.386')}
 [IO.File]::WriteAllText("$patch/WIN.CMD",$before,[Text.Encoding]::ASCII)
 $failure=$null
 try {& $control}catch{$failure=$_.Exception.Message}
 $expectedFailure=$case -in @('missing-setting','duplicate-setting','invalid-name')
 if($expectedFailure){
  if(!$failure){throw "Invalid control accepted: $case"}
  $expected=if($case -eq 'invalid-name'){'Disabled VxD needs an 8.3 name'}else{'Disabled VxD requires exactly one launcher setting'}
  if($failure -ne $expected){throw "Unexpected refusal: $failure"}
 }else{
  if($failure){throw $failure}
  if($PackageProfile){
   & $env:ComSpec /d /c "call `"$patch/WIN.CMD`" --install" > "$c/launch.log" 2> "$c/launch.err"
   if($LASTEXITCODE){throw "Actual launcher regeneration failed: $LASTEXITCODE"}
  }elseif([IO.File]::ReadAllText("$patch/WIN.CMD") -cne $before){throw 'Direct mode changed launcher'}
  $ini=[IO.File]::ReadAllText("$c/WINDOWS/SYSTEM.INI")
  foreach($disabled in $DisabledVxd){
   if($ini -match ('(?im)^device\s*=.*'+[regex]::Escape($disabled)+'\s*$')){throw "Driver re-enabled: $disabled"}
  }
  if($ini -notmatch '(?im)^device=KEEP\.386\s*$'){throw 'Unrelated driver lost'}
  if($case -ne 'multiple' -and $ini -notmatch '(?im)^device=.*ioscmp95\.386\s*$'){throw 'Other adapter lost'}
 }
 $results+=@{case=$case;passed=$true;expectedRefusal=$failure}
}
@{passed=$true;scope='Actual runner control block and WIN.CMD --install regeneration, no guest execution';cases=$results}|
 ConvertTo-Json -Depth 5|Set-Content "$out/result.json"
'PASS six DisabledVxd direct/profile/refusal cases'
