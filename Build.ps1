$ErrorActionPreference='Stop'
Set-Location -LiteralPath $PSScriptRoot
$env:PATH="$PSScriptRoot\.tools\llvm\bin;$PSScriptRoot\.tools\bin;$env:PATH"
Push-Location nativeui
try {
 foreach($step in 'check','lint','test'){
  & blood.exe $step
  if($LASTEXITCODE){throw $step}
 }
 & blood.exe build --release -o DiskDeflator.exe
 if($LASTEXITCODE){throw 'Build failed'}
 if(Test-Path ..\testdata\link){
  $out=& .\DiskDeflator.exe --report "$PSScriptRoot\testdata"
  if($out -ne '7 bytes, 1 files, 1 skipped'){throw "Unexpected scan result $out"}
 }
} finally {Pop-Location}
if(Test-Path portable\scanner.exe){
 if(Test-Path portable-legacy){throw 'Legacy folder already exists'}
 Rename-Item portable portable-legacy
}
New-Item -ItemType Directory -Force portable|Out-Null
Copy-Item nativeui\DiskDeflator.exe 'portable\Disk Deflator.exe'
Copy-Item README.md,LICENSE-Blood.txt,DiskDeflator.ps1,VERSION,dd.cmd portable
.\Smoke.ps1
$items=@("Disk Deflator.exe","DiskDeflator.ps1","dd.cmd","VERSION","LICENSE-Blood.txt","README.md") |ForEach-Object {Join-Path "$PSScriptRoot\portable" $_}
Compress-Archive -LiteralPath $items -DestinationPath Disk-Deflator.zip -Force
Write-Host 'Native build ready.'
