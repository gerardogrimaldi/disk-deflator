<div align="center">
  <img src="https://raw.githubusercontent.com/gerardogrimaldi/disk-deflator/main/art/DiskDeflator.png" width="128" alt="Disk Deflator icon">
  <h1>Disk Deflator</h1>
  <p><strong>Find what is taking up space on your Windows drives.</strong></p>
  <p>Explore folders, discover large files, and clean up with confidence.</p>
  <p><a href="https://github.com/gerardogrimaldi/disk-deflator/releases/latest">Download for Windows</a> · <a href="https://github.com/gerardogrimaldi/disk-deflator/blob/main/MANUAL.md">User manual</a> · <a href="https://github.com/gerardogrimaldi/disk-deflator/issues">Report an issue</a></p>
</div>

## What it does

Disk Deflator is a portable Windows x64 storage analyzer built in [Blood](https://blood-lang.org/). It shows the size, type, and modification date of files and folders so you can find space to recover. Select a drive, your personal files, a program folder, or any local folder and explore the results.

- **Explore storage** with sortable columns, folder sizes, usage bars, name filtering, and a largest-files view.
- **Work with several drives** including removable drives. The sidebar detects drive changes and its sections can be collapsed to make room.
- **Keep a saved index** so browsing an indexed folder can reuse previous results. While the app is open, Windows notifications update changed files and folder totals.
- **Manage files** with single and multiple selection, copy path, Explorer, and Recycle Bin actions for eligible items on fixed drives.
- **Investigate problems** with lock checking, Windows storage settings, installed apps, and actionable messages where available.
- **Automate read-only scans** through the command line or a local MCP server.

## Download and start

1. Download **Disk-Deflator.zip** from the [latest release](https://github.com/gerardogrimaldi/disk-deflator/releases/latest).
2. Extract the entire ZIP to a folder you can write to, such as `C:\Tools\Disk Deflator`.
3. Open **Disk Deflator.exe** to start the app. No installer is required.
4. Select a drive or **Choose folder**. Browse the results as the scan progresses.

The package is for **Windows x64**. Keep the extracted files together. For update checks, GitHub CLI (`gh.exe`) must be installed and authenticated. Double-click **dd.cmd** to check for an update and launch the app. You can also run the executable directly without an update check.

## How it works

The first scan builds an index of accessible files and folders. Disk Deflator saves completed indexes under `%LOCALAPPDATA%\Disk Deflator`, watches the selected tree for changes while it is running, and updates the index from those notifications. A saved index may be stale after the app has been closed. Use **Rescan** when the app reports missed changes or you need to refresh the complete picture.

Sizes represent **logical file sizes**, which may differ from the space Windows reports on disk. Access restrictions, skipped files, compression, sparse files, and hard links can affect the comparison. Partial results are marked in the app.

The app asks for confirmation before requesting deletion through Windows. The Recycle Bin is used for eligible items on fixed drives. Removable-drive files must be managed through Explorer. Some protected, changed, linked, or incompletely scanned paths cannot be deleted from the app. [Read the manual](https://github.com/gerardogrimaldi/disk-deflator/blob/main/MANUAL.md) for details and troubleshooting.

## Command line and MCP

From the extracted folder in PowerShell, for example:

```powershell
.\dd.cmd drives
.\dd.cmd report "C:\Users"
.\dd.cmd list "C:\Users"
.\dd.cmd largest "C:\Users"
.\dd.cmd check
.\dd.cmd update
```

The local MCP server exposes `drives`, `report`, `list`, and `largest` as read-only tools. Setup, output limits, and more examples are in the [manual](https://github.com/gerardogrimaldi/disk-deflator/blob/main/MANUAL.md#command-line-and-mcp).

## Build from source

On Windows x64, install Blood 0.0.26, LLVM, Visual Studio C++ build tools, and the Windows SDK. Put Blood and LLVM on `PATH`, or place them under `.tools\bin` and `.tools\llvm\bin`. From the repository root run:

```powershell
.\Build.ps1
```

The script runs Blood checks and tests, builds the app, performs CLI and MCP smoke tests, and creates `portable\Disk Deflator.exe` and `Disk-Deflator.zip`. Close running copies before rebuilding. The native application lives in `nativeui`.

The native desktop loop includes Blood code under [LICENSE-Blood.txt](LICENSE-Blood.txt).
