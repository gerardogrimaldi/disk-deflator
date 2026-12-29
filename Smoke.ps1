$ErrorActionPreference='Stop'
$dir=Join-Path $PSScriptRoot portable
$tool=Join-Path $dir DiskDeflator.ps1
$image=[IO.File]::ReadAllBytes("$dir\Disk Deflator.exe")
if([BitConverter]::ToUInt16($image,([BitConverter]::ToInt32($image,60)+92)) -ne 2){throw 'GUI must launch without a console'}
$case=Join-Path $env:TEMP ('deflator-test-'+[guid]::NewGuid())
$null=New-Item -ItemType Directory -Path $case
try {
 [IO.File]::WriteAllBytes("$case\sample.bin",[byte[]](1,2,3))
 $r=& "$dir\Disk Deflator.exe" --report $case | ForEach-Object {$_}
 if($r -ne '3 bytes, 1 files, 0 skipped'){throw "Bad CLI result $r"}
 $requests=@(
  @{id=1;method='initialize';params=@{protocolVersion='2025-06-18'}}
  @{method='notifications/initialized'}
  @{id=2;method='tools/list'}
  @{id=3;method='tools/call';params=@{name='largest';arguments=@{path=$case}}}
  @{id=4;method='tools/call';params=@{name='delete';arguments=@{path=$case}}}
  @{id=5;method='tools/call';params=@{name='drives';arguments=@{}}}
 )
 $replies=@($requests|ForEach-Object {$_.jsonrpc='2.0';$_|ConvertTo-Json -Depth 6 -Compress}|powershell.exe -NoProfile -NonInteractive -ExecutionPolicy Bypass -File $tool mcp|ForEach-Object {$_|ConvertFrom-Json})
 if($replies.Count -ne 5 -or $replies[0].result.serverInfo.name -ne 'disk-deflator' -or $replies[1].result.tools.Count -ne 4 -or $replies[2].result.content[0].text -notmatch 'sample.bin' -or !$replies[3].result.isError -or $replies[4].result.content[0].text -notmatch ':\\'){throw ($replies|ConvertTo-Json -Depth 8)}
 'CLI and MCP smoke tests passed'
} finally {
 Remove-Item -LiteralPath "$case\sample.bin" -ErrorAction SilentlyContinue
 [IO.Directory]::Delete($case)
}
