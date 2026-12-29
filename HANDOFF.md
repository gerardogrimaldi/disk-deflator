# Disk Deflator handoff

## 2026-12-29 merge

Local main now includes ui/clean-navigator through ca84efc by fast-forward. The source matches the tested 1.0.7 portable build. The branch remains available. No push or release was made during the merge.

Next QA should use disposable files to verify single and batch recycling and recovery. Check long paths, narrow windows, multiple drives and scrolling across page boundaries. The previous UI tests stopped at Cancel.

Disk Deflator 1.0.7 is a portable Windows x64 disk analyzer. Launch from the desktop shortcut or run `portable\dd.cmd`. Both entry points check the authenticated private GitHub release before launching. Run `portable\Disk Deflator.exe` for offline use.

Primary source is `nativeui/main.blood`. Keep the GUI and scanner in Blood. Windows API glue lives in `nativeui/win.c` and `nativeui/cache.c`. The application uses Blood's unified title bar. Preserve keyboard navigation and test at 150% scaling.

## 1.0.7 sidebar checkpoint

Eight full-width buttons use native symbols with decorative overlays and text labels. Locations and Windows group the shortcuts. Choose folder is primary. Each drive shows free space and percent used with a low-space color change. The full-width status bar and embedded brand icon remain in place.

Verified on Windows at 150% with the portable executable, including Refresh drives, live status and the embedded icon. Build.ps1 passed check, lint, six Blood tests and CLI/MCP smoke checks. Local build only. No 1.0.7 release published.

## Navigator and icon

The navigation bar is a single row across the full bottom edge below both panes. It holds the current path, parent navigation, Copy path, page controls when needed, and an activity indicator. During a scan it shows files and bytes read and a Stop scan button. When idle it reports watcher health.

Both file views support sortable headers, right-click item menus, and multi-selection. Checked rows remain selected through sorting. The selection controls copy paths or ask Windows to recycle the eligible items together. Preserve confirmation and the Windows path safeguards. Native CLI commands return exit code 2 for an invalid directory.

The original icon files are `art/DiskDeflator.png` and `art/DiskDeflator.ico`. `InstallIcon.ps1` embeds the multi-size Windows icon and a small RGBA sidebar image in the portable executable. The GUI loads that image from the executable when the window opens. Keep the desktop shortcut on the updater entry point and set its IconLocation to the portable executable or the ICO.

## Live index

Startup through Shell.at tries the schema-versioned snapshot in %LOCALAPPDATA%\Disk Deflator before starting a scan. nativeui/cache.c stores snapshots per volume serial and exact scan root and publishes them atomically. The watcher handles live changes, with deferred checkpoints and a normal-exit save. Changes while closed require a manual reconciliation scan. Browse uses a breadth-first queue with priority for a newly opened directory. Aggregate each file once into all ancestors. Pending counts mark partial sizes. The initial scan yields after 256 operations. The watcher subscribes before scanning. ReadDirectoryChangesW uses one overlapped handle with a 64 KiB buffer. Events queue during the first scan. Polling drains notifications without a periodic file walk. A folder choice under the current root reuses the index. A different root replaces it. Epochs invalidate old timers. Paired moves reparent entries and preserve descendants. Other changes reconcile current metadata and adjust ancestor totals. Only new directories get enumerated. Never trigger a full rescan automatically after cleanup. Manual Rescan is the fallback for missed notifications.

One root per window. Windows can delay notifications until handles close. Overflow, unavailable volumes and long paths can require manual recovery. Largest files sorts the in-memory index when sizes change. Stress-test very busy drives and memory usage. Command line and MCP processes perform independent scans.

## Verification

Run Build.ps1 from the repository root. It checks, lints, tests and builds Blood, stages portable files, runs Smoke.ps1 and generates Disk-Deflator.zip. The local testdata junction fixture is optional. Check create, resize, rename, move, delete and nested folder additions using disposable files. Verify header drag, maximize, restore, scan cancellation and a folder rename while it is open. Never test deletion on personal data.

## Distribution

GitHub repository gerardogrimaldi/disk-deflator is private. Use gh authenticated for github.com. For a new stable release update VERSION and the Blood help version, build, commit and push main, then run gh release create vX.Y.Z Disk-Deflator.zip --target main --title vX.Y.Z --generate-notes. Check dd.cmd check and test dd.cmd update on a disposable extracted copy before using on a live install. Update requires the six packaged files. Keep the asset name stable. Do not publish local caches, fixture paths, logs or portable binaries to source control.

MCP uses PowerShell stdio. Preserve the explicit read-only allowlist and keep diagnostic text off stdout. No deletion, process termination or elevation via MCP. See README.md for client config.

## Integrated navigator

Commit d0bf3f6 preserves the prior sidebar. Run the portable executable directly. Sidebar actions use flat resting backgrounds, hover feedback and a single mint primary action. Folder and document symbols distinguish file types. Tighter rows and a path icon keep navigation compact. The cache format and CLI are unchanged.

Verified the running portable build at 1680 x 1110 with cached C drive data, live watching, folder rows, path bar and app icon. Six tests, lint, check and CLI/MCP smoke passed. If packaging fails during Replace, close old preview instances before rebuilding. Still check multiple volumes, long names and narrow windows interactively.

## Docked browser and themed actions

The Folders table runs to the sidebar, right edge and status bar. Headers stay fixed. The summary distinguishes cached and incomplete sizes. The right-hand scrollbar supports dragging, track clicks and wheel input within each 40-item page. Check the viewport allowance if toolbar height changes.

Right-click opens the Blood actions dialog. Delete and Delete selected require a second warning. Keep the confirmation and initial action horizontally separated. Native win.c checks paths immediately before requesting Windows recycling. Never bypass the Blood warning when adding entry points. Windows may still prompt for permanent deletion. Cancel that prompt to keep recovery possible.

Tested drag to end, wheel up, sorting, folder menu, warning and Cancel. No destructive operation tested. Build.ps1 passed lint, six tests and CLI/MCP smoke. Check batch warnings, long paths, and resize behavior in future QA.

## Results selection bar

Results now use the same folder and document icons as Browse. With one result selected, the bottom bar shows its path and Copy path targets it. Up still navigates from the current directory. Open folder or Check locks, Explorer and eligible Delete actions follow selection. Checked items use the separate batch actions. Wide windows also show counts when paging is hidden. Verified the running root selection and nested directory path, six tests, lint, CLI and MCP smoke checks. The test instance reported missed changes, so cached sizes may need a manual rescan.

## Page selection and Windows recycling

Both headers toggle indexed items on the current 40-row page. A partial selection shows a minus. Selection survives page switches. Clear removes the full selection. The browser reserves space for the batch toolbar and status note.

After the Blood confirmation and path validation, single and batch actions use Windows IFileOperation with recycling and the elevation prompt flag. Do not silently force permanent deletion or bypass protected paths. Locked files may need Check locks. The OS may cancel or partially complete a batch. Test actual UAC and batch behavior with disposable fixtures. Verified a single disposable file recycled, a size mismatch rejected, and header select and clear in the running app. Seven tests, lint and CLI/MCP smoke checks passed. The missed-change status is still under investigation.

## Console-free desktop startup

Build.ps1 sets the packaged PE32+ subsystem to Windows GUI after icon embedding. Keep explicit pipelines when capturing command output from the GUI executable in PowerShell. Use portable\dd.cmd for interactive CLI or MCP. Smoke.ps1 verifies the subsystem and CLI/MCP output. The local desktop shortcut now includes -WindowStyle Hidden for its PowerShell updater. Existing running console builds need to exit normally for their terminal to disappear.

## Navigation regression fixes

File clicks stay in Browse. Refresh preserves browsing position, and a shrinking list falls back to the last populated page. Folder, view and filter changes clear hidden checks. Paging and sorting preserve batch checks. A live move out of the current folder clears stale actions. Batch confirmation compares the current indexed IDs, paths, sizes, modification times and skipped counts with the reviewed selection before calling Windows. This is an index check, not a guarantee against external changes.
Verified Refresh at the bottom of C drive with a file selected. Build passed ten Blood tests, lint and CLI/MCP smoke checks. Missed watcher events remain a separate issue.

## Navigation consistency

My files, Program Files and the folder picker open Browse. View results explicitly opens the indexed results view. Browse folders returns from results or progress. Refresh drives only updates volume data. Browser rescans retain the active folder and viewport. Results rescans restore the directory by path after rebuilding the index. A new scan target resets the return path so Stop cannot navigate back to a different drive.

12 tests, lint, CLI and MCP smoke passed. Verified a My files round trip and Refresh drives with the browser scrolled down. No full disk rescan or physical second-drive test was run. Watcher missed-event handling still needs work.

## 2026-12-29 unified browser and drive review

Supersedes the earlier separate results screen and View results button. Drive Scan and Rescan use scan_in_browser. Browse reuses the index or starts one if absent. Folder picker, locations, scanning, completed results, filters and Largest files all share the Folders viewport and scroll rail. CLI continues to use the underlying index. See UI-SCAN-REVIEW.md for tested behavior and outstanding cases.
