# Disk Deflator handoff

Primary source is nativeui/main.blood. Keep the GUI and scanner in Blood. Windows API glue lives in nativeui/win.c. The GUI uses Blood's unified toolbar so the OS caption buttons share the top of the app. Preserve keyboard navigation and test at 150% scaling.

## Live index

Startup through Shell.at tries the schema-versioned snapshot in %LOCALAPPDATA%\Disk Deflator before starting a scan. nativeui/cache.c stores snapshots per volume serial and exact scan root and publishes them atomically. The watcher handles live changes, with deferred checkpoints and a normal-exit save. Changes while closed require a manual reconciliation scan. Browse uses a breadth-first queue with priority for a newly opened directory. Aggregate each file once into all ancestors. Pending counts mark partial sizes. The initial scan yields after 256 operations. The watcher subscribes before scanning. ReadDirectoryChangesW uses one overlapped handle with a 64 KiB buffer. Events queue during the first scan. Polling drains notifications without a periodic file walk. A folder choice under the current root reuses the index. A different root replaces it. Epochs invalidate old timers. Paired moves reparent entries and preserve descendants. Other changes reconcile current metadata and adjust ancestor totals. Only new directories get enumerated. Never trigger a full rescan automatically after cleanup. Manual Rescan is the fallback for missed notifications.

One root per window. Windows can delay notifications until handles close. Overflow, unavailable volumes and long paths can require manual recovery. Largest files sorts the in-memory index when sizes change. Stress-test very busy drives and memory usage. Command line and MCP processes perform independent scans.

## Verification

Run Build.ps1 from the repository root. It checks, lints, tests and builds Blood, stages portable files, runs Smoke.ps1 and generates Disk-Deflator.zip. The local testdata junction fixture is optional. Check create, resize, rename, move, delete and nested folder additions using disposable files. Verify header drag, maximize, restore, scan cancellation and a folder rename while it is open. Never test deletion on personal data.

## Distribution

GitHub repository gerardogrimaldi/disk-deflator is private. Use gh authenticated for github.com. For a new stable release update VERSION and the Blood help version, build, commit and push main, then run gh release create vX.Y.Z Disk-Deflator.zip --target main --title vX.Y.Z --generate-notes. Check dd.cmd check and test dd.cmd update on a disposable extracted copy before using on a live install. Update requires the six packaged files. Keep the asset name stable. Do not publish local caches, fixture paths, logs or portable binaries to source control.

MCP uses PowerShell stdio. Preserve the explicit read-only allowlist and keep diagnostic text off stdout. No deletion, process termination or elevation via MCP. See README.md for client config.
