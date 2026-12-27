# V2000 Pro Java — development status (2026-12-28)

**Not a flashable Java firmware release.** This directory contains a tested host-side JAR screening tool, not a Java VM or installer on the phone.

## Verified input
- Full PAC supplied by the user: UMS9117 / MOCOR_MOCOR_20A_MP_W20.46.4.
- SHA-256: b06cd74cf27437afc6c077eda2e2ae02965d787c7645ccf4eccbfe4ea3800ab6
- Previous FM patch remains experimental, untested on hardware. Required FM allowlist (MHz): 92.1, 92.8, 93.0, 102.5, 107.6.
- No confirmed usable JVM was found in the available full firmware. Marker absence is not proof of absence.
- The new community firmware announcement documents offline mapping and no FM: https://mitmachim.top/post/1322706
- The community developer announced a separate future Java edition: https://mitmachim.top/topic/103573/המלצה-גרסה-משופרת-לuniwa-v2000-כאן-תוכלו-להגיב./846
- This project has not obtained the new edition or Java engine; no attempt to access gated content without permission.

## Tested host-side preparation
Run:
```
python3 java/jar_probe.py example.jar
python3 -m unittest discover -s java -v
```

8 unit tests passed locally. The tool checks ZIP size/member bounds and paths, manifest MIDlet entry declarations, class headers and legacy versions, plus crude API string markers. It neither executes code nor proves bytecode validity, CLDC preverification, network isolation, or mobile compatibility. Synthetic class headers in tests are deliberately not executable Java applications.

## Release gates — currently BLOCKED
1. Obtain authorized compatible JVM/CLDC/MIDP implementation and verify target ABI, memory and license.
2. Port and test display, keypad, timers, filesystem, heap, MIDlet lifecycle and class loading; enforce offline policy at runtime (not by string scanning).
3. Link into exact PAC using verified application/menu hooks; check ranges, CRC and recovery path.
4. On a spare V2000, verify boot, phone calls/VoLTE, FM restrictions across all entry paths, JAR install/launch/exit, low-memory handling, and offline mapping with optional external Bluetooth GPS. Restore the original firmware if any gate fails.
5. Only after hardware tests, publish the verified PAC with its hash and explicit compatible hardware revision.

No final release or working device-side JAR support is claimed.
