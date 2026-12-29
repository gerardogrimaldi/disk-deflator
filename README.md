# Disk Deflator for Windows x64

Launch Disk Deflator.exe. The app opens in Folders. On launch the app loads the saved index for the first drive, or scans it if there is no saved index. Browse shows files and folders with their type, byte size, and local modification time. The bottom navigation bar shows the current path, Up and pagination when available, and disk-reading progress or live watcher status. Copy path puts the current path on the clipboard. Use the parent row or Up to go back. Click a column heading to sort, and click it again to reverse the order. Right-click a row for its item menu. Check several rows to copy their paths or recycle them together. Folder sizes and usage bars update progressively. A plus indicates a running total and an asterisk indicates skipped entries. Select a folder to enter it or Up to return. Browse within the same drive reuses the index. Stop scan cancels the initial calculation. Folders only filters completed results. Use Refresh to reload a browsing preview. Choose a drive, your profile, an installation folder or another local folder. One scan runs at a time. Selecting another location replaces the scan. Stop scan discards partial results. Refresh drives updates capacity after attaching a drive.

After the first scan, Windows notifications update individual files and folder totals. Renames and moves within the watched tree reuse the index when Windows supplies a pair. New folders are indexed as they appear. Selecting an indexed folder reuses it. Switching to another root replaces the index. Changes can arrive after a writer closes its file. If notifications overflow or are unavailable, the window warns you. Rescan manually to recover. No periodic full scan runs. Drag the header to move the window.

Bars show relative usage. Select a row to see its path and actions. Select a folder again to open it. Up returns to the parent. Largest files searches across the scan and displays the largest 1,000 matches. Filter compares names with ASCII case folding. Tab and Space operate buttons.

Sizes are logical bytes. Hard links may count more than once. Sparse files, compression and skipped paths can make totals differ from volume usage. A large directory or slow disk may delay cancellation. The app saves completed indexes under %LOCALAPPDATA%\Disk Deflator. It checkpoints changes while running and saves on normal exit. On reopening it uses those saved sizes and watches for new changes. Use Rescan to include changes from while the app was closed or after Windows reports missed notifications.

Use Installed apps to uninstall software. Check locks queries Windows Restart Manager for a selected file. Save your work, close reported apps and retry. Windows may hide some locks. Disk Deflator never kills processes or overrides permissions. Use Show in Explorer for blocked paths.

Recycle requests Windows recycling on eligible local fixed drives. Check the path carefully. Folder operations include current contents, even changes since scanning. Cancel any Windows offer of permanent deletion if you need recovery. Recycled files still occupy space until emptied. Protected folders, incomplete subtrees, links and long paths have cleanup restrictions.

## Development

The nativeui folder contains the Blood application and UI. win.c connects to Windows drive, shell, folder picker and Restart Manager APIs. Build.ps1 uses Blood 0.0.26 and LLVM from .tools with Windows SDK and C++ build tools. Close the executable before rebuilding. The legacy Windows Forms project is separate.

For a read-only scan from PowerShell run
    & '.\Disk Deflator.exe' --report 'C:\Users' | Out-String



## Updates and terminal

Double-click dd.cmd to check for a newer stable private GitHub release and launch. Run Disk Deflator.exe directly for offline use. Updates require GitHub CLI (gh.exe) authenticated with read access to gerardogrimaldi/disk-deflator. Close other copies before updating. The launcher checks the archive against GitHub's SHA-256 asset digest, stages six known files and restores backups on replacement errors. The repository and its release publishers must be trusted. There is no independent signing key.

From the extracted folder run these commands in PowerShell.

    .\dd.cmd check
    .\dd.cmd update
    .\dd.cmd drives
    .\dd.cmd report "C:\Program Files"
    .\dd.cmd list "C:\Users"
    .\dd.cmd largest "C:\Users"

The wrapper shows up to 1,000 rows. Native options are --help, --drives, --report, --list and --largest. Each command scans its own target and does not attach to an open window. Paths with spaces need quotes. Sizes are logical bytes. List columns are type, bytes, file count, skipped count and full path, separated by tabs.

## MCP

Use a local stdio client. Replace the example script path with your extracted path.

    {
      "mcpServers": {
        "disk-deflator": {
          "command": "powershell.exe",
          "args": ["-NoProfile", "-NonInteractive", "-ExecutionPolicy", "Bypass", "-File", "C:\\Tools\\Disk Deflator\\DiskDeflator.ps1", "mcp"]
        }
      }
    }

The four tools are drives, report, list and largest. All except drives take a path string. Results are read-only and limited to 100 rows for MCP. A connected client can see local filenames and sizes accessible to your account. No remote service or MCP deletion tool is started.

## Rebuild

Use Blood 0.0.26 on Windows x64, LLVM, Visual Studio C++ build tools and the Windows SDK. Put blood.exe and LLVM on PATH or use .tools\bin and .tools\llvm\bin. Run .\Build.ps1. The native desktop loop derives from Blood ui.app.run under LICENSE-Blood.txt.
