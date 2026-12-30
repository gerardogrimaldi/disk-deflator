# Disk Deflator user manual

Disk Deflator helps you explore storage on Windows x64. This guide covers the current native app, its portable launcher, and its read-only command-line and MCP interfaces.

## Contents

- [Install and start](#install-and-start)
- [Choose a drive or folder](#choose-a-drive-or-folder)
- [Browse and find files](#browse-and-find-files)
- [Select, inspect, and delete](#select-inspect-and-delete)
- [Scans and live changes](#scans-and-live-changes)
- [Understand sizes and warnings](#understand-sizes-and-warnings)
- [Updates](#updates)
- [Command line and MCP](#command-line-and-mcp)
- [Troubleshooting](#troubleshooting)

## Install and start

1. Download `Disk-Deflator.zip` from [GitHub Releases](https://github.com/gerardogrimaldi/disk-deflator/releases/latest).
2. Extract the whole archive to a writable folder. Keep all its files together.
3. Open `Disk Deflator.exe`. Choose a location to browse or scan.

The executable starts directly. `dd.cmd` checks for an update before launching, and requires GitHub CLI to be installed and authenticated for that check. The app can still be launched directly when offline. Saved indexes are stored separately under `%LOCALAPPDATA%\Disk Deflator`.

## Choose a drive or folder

The sidebar lists detected drives, their free space, and buttons to browse or scan each one. Removable drives are labeled. **Refresh drives** checks the list again. Drive changes are also detected while the app is running.

Under **Locations**, choose a folder, your files, Program Files, or Program Files (x86). Under **Windows**, open Installed apps, the Recycle Bin, or Storage settings. The Locations and Windows headings can be expanded or collapsed. They can also fold automatically as more drives need room.

## Browse and find files

- Open a folder by selecting it. Use **Parent folder** or **Up** to return.
- Select **Name**, **Type**, **Size**, or **Date modified** to sort. Select the same heading again to reverse the order.
- Use **Folders only**, **Largest files**, and **Filter by name** to narrow the view. Largest files searches across the current scan and shows up to 1,000 matches. Name filtering uses ASCII case folding.
- Page controls appear when needed. The bottom bar shows the path, available item actions, and scan or watcher status. **Copy path** copies the displayed path.
- A relative usage bar helps compare sizes. **Stop scan** cancels a scan in progress.

## Select, inspect, and delete

Select a file to see its actions. Right-click an item to open its menu, which can offer **Open folder**, **Show in Explorer**, **Copy path**, **Check locks**, and **Delete** depending on the item. Check multiple rows to copy paths or request deletion together. Use the header checkbox to select the current page and **Clear** to clear the selection.

**Check locks** asks Windows Restart Manager which processes may be using a selected file. Save your work and close any relevant app before trying again. Windows may not report every lock.

For eligible items on fixed local drives, Delete asks for confirmation and sends a recycle request to Windows. A folder action includes its current contents, even if they changed after scanning. Windows may request permission or offer permanent deletion. Cancel that offer if you need recovery. Items in the Recycle Bin continue to use space until it is emptied. The app directs removable-drive cleanup to Explorer.

Some selections cannot be deleted through the app, including protected paths, changed items, links, or incomplete scan results. Depending on the issue, the message can offer Explorer, Installed apps, Storage, Rescan, or Uncheck. The app does not kill processes or override permissions.

## Scans and live changes

The app builds a file index during a scan and saves completed results. Selecting an indexed folder reuses those results. Windows notifications update files and folder totals while the app is open, including supported moves and renames. Newly created folders are indexed as they appear. Updates can arrive after a program closes the file it was writing.

Only one scan runs at a time. Choosing another scan location replaces the active scan. Stopping a scan discards its partial results. If Windows notifications are unavailable or overflow, the app warns that changes were missed. Select **Rescan** to rebuild the index. Rescan also captures changes that occurred while the app was closed. The app does not run periodic full rescans.

## Understand sizes and warnings

Sizes are logical bytes. Windows disk usage can differ because of compression, sparse files, hard links, inaccessible items, and other filesystem behavior. A `+` indicates a running total. An asterisk or **partial sizes** indicates skipped entries. An unavailable size means the app could not calculate it. A saved index may be out of date.

## Updates

The portable launcher uses GitHub CLI (`gh.exe`) to query the latest GitHub release. Install and authenticate GitHub CLI to use it. Close other running copies before updating. In PowerShell from the extracted folder:

```powershell
.\dd.cmd check
.\dd.cmd update
```

Double-clicking `dd.cmd` attempts an update and then launches the app. Updates verify the release asset against the SHA-256 digest supplied by GitHub, stage the package, and restore backups if replacement fails. The repository and release publishers must be trusted. There is no independent signing key.

## Command line and MCP

The wrapper commands scan their own target and do not connect to the running window. Paths containing spaces need quotes.

```powershell
.\dd.cmd help
.\dd.cmd drives
.\dd.cmd report "C:\Users"
.\dd.cmd list "C:\Program Files"
.\dd.cmd largest "C:\Users"
```

The wrapper returns up to 1,000 rows. Native executable options include `--help`, `--drives`, `--report`, `--list`, and `--largest`. List output is tab-separated and includes type, bytes, file count, skipped count, and full path. Scans use local absolute folder paths and report logical sizes.

For a local MCP client, adjust the path to the extracted `DiskDeflator.ps1`:

```json
{
  "mcpServers": {
    "disk-deflator": {
      "command": "powershell.exe",
      "args": ["-NoProfile", "-NonInteractive", "-ExecutionPolicy", "Bypass", "-File", "C:\\Tools\\Disk Deflator\\DiskDeflator.ps1", "mcp"]
    }
  }
}
```

The read-only tools are `drives`, `report`, `list`, and `largest`. All except `drives` require a `path` string. MCP output is limited to 100 rows. A connected client can see the local filenames and sizes accessible to your account. No MCP deletion tool is provided.

## Troubleshooting

- **A size is missing or partial.** The account may not have access, or the scan skipped entries. Check the folder in Explorer and rescan when appropriate.
- **The app reports missed changes or saved sizes may be outdated.** Select **Rescan** to rebuild the index.
- **A file cannot be deleted.** Check the message and available actions. Use **Check locks** for a file, close programs using it, and retry. Use Explorer or Windows settings for blocked and removable-drive items.
- **The update check fails.** Verify GitHub CLI is installed, authenticated, and can access GitHub. Launch `Disk Deflator.exe` directly if needed.
- **A drive was connected or removed.** Check the sidebar or use **Refresh drives**.
