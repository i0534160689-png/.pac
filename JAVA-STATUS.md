# V2000 Pro — status 2026-12-31

**Not a final PAC. Do not flash the ARM object.**

Verified GitHub Actions run: https://github.com/i0534160689-png/.pac/actions/runs/52853609508 (success).

- Native C reads stored and DEFLATE-compressed ZIP/JAR members through a bounded read-at callback, checks CRC, parses legacy class files, and runs a restricted static no-argument integer method.
- Host tests: 11 VM assertions, 3 Python harness tests, 11 native JAR tests, 8 screening tests, and a native C smoke test passed. The native C smoke test also ran successfully on emulated ARM Linux.
- ARM Thumb relocatable object compiled and checked for unresolved symbols. Build artifact contains objects and checksums, not firmware. No MOCOR device execution or ABI integration has been verified.
- Limitations: no full Java VM, object model, method calls, CLDC runtime library, MIDP APIs, GUI, app lifecycle, on-device JAR manager, or verified Java isolation. Not a security sandbox. No offline maps integration. Previous five-station FM patch is experimental and remains hardware-untested.

The final PAC release remains blocked on full VM/MIDP implementation, MOCOR integration and testing on a physical V2000. No final release is claimed. The current community forum still does not provide a publicly accessible verified Java firmware: https://mitmachim.top/topic/103573/המלצה-גרסה-משופרת-לuniwa-v2000-כאן-תוכלו-להגיב./1116
