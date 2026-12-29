param(
 [ValidateSet('launch','check','update','mcp','drives','report','list','largest','help')]
 [string]$Command='launch',
 [string]$Path
)
$ErrorActionPreference='Stop'
$OutputEncoding=[Console]::OutputEncoding=[System.Text.UTF8Encoding]::new($false)
[Console]::InputEncoding=[System.Text.UTF8Encoding]::new($false)
$repo='gerardogrimaldi/disk-deflator'
$version=[version](Get-Content -Raw -LiteralPath "$PSScriptRoot\VERSION").Trim()
$exe=Join-Path $PSScriptRoot 'Disk Deflator.exe'

function Update-Deflator([bool]$install) {
 $gh=(Get-Command gh.exe -CommandType Application -ErrorAction Stop).Source
 $raw=& $gh api --hostname github.com "repos/$repo/releases/latest"
 if($LASTEXITCODE){throw 'GitHub release unavailable. Verify gh auth status.'}
 $release=$raw|ConvertFrom-Json
 if($release.tag_name -notmatch '^v(\d+\.\d+\.\d+)$'){throw 'Unexpected release version'}
 $latest=[version]$Matches[1]
 if($latest -le $version){return "Up to date ($version)"}
 if(!$install){return "Available $latest (installed $version)"}
 $asset=@($release.assets|Where-Object name -eq 'Disk-Deflator.zip')
 if($asset.Count -ne 1 -or $asset[0].digest -notmatch '^sha256:[a-f0-9]{64}$'){throw 'Missing release checksum'}
 $stage=Join-Path $PSScriptRoot ('.stage-'+[guid]::NewGuid())
 $null=New-Item -ItemType Directory -Path $stage
 $files=@('Disk Deflator.exe','README.md','LICENSE-Blood.txt','DiskDeflator.ps1','dd.cmd','VERSION')
 $installed=@()
 try {
  & $gh release download $release.tag_name --repo "github.com/$repo" --pattern Disk-Deflator.zip --dir $stage
  if($LASTEXITCODE){throw 'Download failed'}
  $zip=Join-Path $stage 'Disk-Deflator.zip'
  if(('sha256:'+(Get-FileHash -LiteralPath $zip -Algorithm SHA256).Hash) -ne $asset[0].digest){throw 'Checksum mismatch'}
  Add-Type -AssemblyName System.IO.Compression.FileSystem
  $bundle=[IO.Compression.ZipFile]::OpenRead($zip)
  try {
   foreach($name in $files){
    $entry=$bundle.GetEntry($name)
    if(!$entry -or $entry.Length -gt 100MB){throw "Bad entry $name"}
    [IO.Compression.ZipFileExtensions]::ExtractToFile($entry,(Join-Path $stage $name))
   }
  } finally {$bundle.Dispose()}
  if((Get-Content -Raw -LiteralPath "$stage\VERSION").Trim() -ne $latest.ToString()){throw 'Version mismatch'}
  foreach($name in $files){
   [IO.File]::Replace("$stage\$name","$PSScriptRoot\$name","$stage\$name.bak")
   $installed+=$name
  }
  "Updated to $latest"
 } catch {
  foreach($name in $installed){[IO.File]::Copy("$stage\$name.bak","$PSScriptRoot\$name",$true)}
  throw
 } finally {
  if([IO.Path]::GetDirectoryName($stage) -eq $PSScriptRoot -and [IO.Path]::GetFileName($stage) -match '^\.stage-[a-f0-9-]{36}$'){
   Remove-Item -LiteralPath $stage -Recurse -Force
  }
 }
}
function Read-Disk([string]$op,[string]$folder,[int]$limit=100){
 if($op -cnotin 'drives','list','report','largest'){throw 'Unknown tool'}
 if($op -eq 'drives'){$rows=@(& $exe --drives | ForEach-Object {$_})}
 else {
  if($folder -notmatch '^[A-Za-z]:\\' -or !(Test-Path -LiteralPath $folder -PathType Container)){throw 'Supply an existing local absolute directory'}
  $item=Get-Item -LiteralPath $folder -Force
  if($item.Attributes -band [IO.FileAttributes]::ReparsePoint){throw 'Choose a physical folder'}
  $target=$item.FullName
  if($target.EndsWith('\')){$target+='.'}
  $seen=0; $rows=@(& $exe "--$op" $target |ForEach-Object {if($seen -lt $limit){$_};$seen++})
 }
 if($LASTEXITCODE){throw "Scanner failed ($LASTEXITCODE)"}
 $rows -join [Environment]::NewLine
}
function Start-DiskMcp {
 $tools=@(foreach($name in 'drives','report','list','largest'){
  $schema=@{type='object';properties=@{};additionalProperties=$false}
  if($name -ne 'drives'){
   $schema.properties.path=@{type='string';description='Absolute local Windows folder'}
   $schema.required=@('path')
  }
  $description=@{drives='Volumes, total and free bytes';report='Recursive logical size, files and skips';list='Up to 100 direct children by size with byte, file and skip counts';largest='Up to 100 largest files recursively with byte, file and skip counts'}
  @{name=$name;inputSchema=$schema;description=$description[$name];annotations=@{readOnlyHint=$true;destructiveHint=$false}}
 })
 while($null -ne ($line=[Console]::ReadLine())){
  $reply=@{jsonrpc='2.0';id=$null}
  try {
   $request=$line.TrimStart([char]0xFEFF)|ConvertFrom-Json
   if($null -eq $request.id){continue}
   $reply.id=$request.id
   switch($request.method){
    'initialize' {
     $protocol=$request.params.protocolVersion
     if($protocol -notin '2024-11-05','2025-03-26','2025-06-18','2025-11-25'){$protocol='2025-06-18'}
     $reply.result=@{protocolVersion=$protocol;capabilities=@{tools=@{}};serverInfo=@{name='disk-deflator';version=$version.ToString()}}
    }
    'ping' {$reply.result=@{}}
    'tools/list' {$reply.result=@{tools=$tools}}
    'tools/call' {
     try {
      $output=Read-Disk $request.params.name $request.params.arguments.path
      if(!$output){$output='No entries'}
      $reply.result=@{content=@(@{type='text';text=$output})}
     } catch {$reply.result=@{isError=$true;content=@(@{type='text';text=$_.Exception.Message})}}
    }
    default {$reply.error=@{code=-32601;message='Unknown method'}}
   }
  } catch {$reply.error=@{code=-32700;message='Invalid JSON'}}
  [Console]::WriteLine(($reply|ConvertTo-Json -Depth 12 -Compress))
 }
}
switch($Command){
 'mcp' {Start-DiskMcp}
 'check' {Update-Deflator $false}
 'update' {Update-Deflator $true}
 'launch' {
  try {Update-Deflator $true} catch {Write-Warning $_.Exception.Message}
  Start-Process -FilePath $exe
 }
 'help' {'dd launch | check | update | drives | report PATH | list PATH | largest PATH | mcp'}
 default {Read-Disk $Command $Path 1000}
}
