# FM radio station restriction — UNIWA V2000

Target: supplied full edition (file SHA256 b06cd74cf27437afc6c077eda2e2ae02965d787c7645ccf4eccbfe4ea3800ab6). This is **not a flashable firmware**.

## Policy

Allowed MHz: 92.8, 93.0, 102.5, 107.6, 92.1. Firmware uses units of 0.1 MHz. Default chosen: 92.8 MHz. Up/down cycle through approved stations in frequency order; manual requests outside the list must be rejected; on startup an invalid saved station falls back to 92.8. A real unrestricted RF auto-seek is to be replaced by allowlisted selection. Timer recordings, headset controls, background playback, and saved stations must also use the gate.

## Development results

The provided PAC was read without modification. Static Thumb disassembly found FM code using 875–1080 units and separate tuning and automatic-search paths. The radio app's tuning path calls a lower-level ARM veneer; the search path uses another lower-level call. Restricting a UI input alone would therefore not establish enforcement.

`fm_allowlist.c` is original, portable C logic; `test_fm_allowlist.c` exercises every 16-bit frequency input (65,536 values), exact acceptance of five stations, startup fallback, preset listing, and traversal in both directions. Host tests passed. No ARM linking, firmware integration, hardware testing or release PAC has been completed.

## Run host tests

```sh
cc -std=c11 -Wall -Wextra -Werror -O2 test_fm_allowlist.c -o test_fm
./test_fm
```

## Release gates

- Verify exact firmware, ARM ABI and all tuner/seek call paths.
- Integrate the policy at the common tuning boundary, with a safe default at radio start; eliminate hardware seek outside the allowlist.
- Test existing presets, manual edits, headset buttons, background and timed radio paths; preserve normal radio exit.
- Check PAC integrity, then test on a recoverable physical V2000. No third-party firmware is distributed in this repository.

Do not treat the portable test result as proof that the phone enforces the restriction.
