# Disk Deflator UI and scan review

Reviewed the portable Windows build on 2026-12-29 at 150 percent scale.

## Changes and verification

| Scenario | Result |
| --- | --- |
| USB attached | Detected real NTFS removable E alongside fixed C. Both cards fit at 1120 x 740 and 860 x 630 logical pixels. C, D and E were subsequently verified together at both sizes. Additional drives stack vertically and the sidebar scrolls below the app title. |
| Arrival during use | A temporary X drive mapping appeared automatically, with a toast. It did not replace the active view or trigger a new scan. DriveWatch queries metadata every two seconds. |
| Active volume removed | Removing the test mapping cleared its rows, active scan context and old paths, and returned to Storage overview. The test mapping was cleaned up. |
| Drive letter reuse | Unit tests cover different volume tokens at the same letter, state invalidation and pending confirmation reset. Cache writes compare the current token with the scan token. |
| Explicit USB scan | E reported 9,041,688,765 logical bytes, 977 files and one skipped item. The CLI and GUI agreed. The unreadable folder displays Unavailable. The test did not write to E. |
| Scan navigation | Scan and completion use the folder browser. Verified size sorting, opening a child directory and returning to the parent. Search, directory filtering, largest files, selection, paging and path actions share one table. |
| Duplicate file names | Largest files uses node IDs for the full path. Tested two matching names in separate folders. |
| Narrow layout | Compact sidebar and narrower columns retain both drive actions. Size bars are omitted at narrow widths to leave room for filenames. |
| Removable cleanup | Built-in recycle actions are unavailable for Windows removable media. Explorer remains available. Some external disks identify as fixed. |
| Build | Blood check, lint, 16 tests and CLI/MCP smoke passed. |

## Still to verify

- Physically unplugging a USB drive during a long read, safe removal with a watcher open, a real same-letter replacement, and a locked encrypted volume. The live removal test used a mapped drive. Metadata polling and UI callbacks can be delayed by slow devices.
- Test sustained filesystem churn. A missed-event warning was observed on C. This build does not guarantee recovery from a watcher overflow or reconcile offline changes automatically. Rescan explicitly if warned.
- Windows drives without a letter are excluded. The program keeps one active scan context. Selecting another volume replaces it. Browse may use cached sizes. Scan requests a fresh walk.
- No destructive tests were performed on removable media. No release published.
