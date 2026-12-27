# FM radio station restriction — UNIWA V2000

**Experimental integration only: not approved for flashing.** No firmware binary is redistributed by this repository.

Target: supplied full edition, SHA256 b06cd74cf27437afc6c077eda2e2ae02965d787c7645ccf4eccbfe4ea3800ab6.

Allowed MHz: 92.8, 93.0, 102.5, 107.6, 92.1. Default 92.8 MHz. The experimental integration gates the identified tuner dispatch, disables unrestricted RF auto-seek, normalizes three identified restore paths, and replaces the identified stepped frequency path with allowlisted selection.

## Results

- Portable C policy tested for all 65,536 16-bit inputs.
- The experimental generator was run on the exact source file. It assembled ARM hooks and validated their modeled behavior for all 65,536 inputs.
- Resulting PAC: 52,577,042 bytes, 299 changed bytes, both PAC CRCs verified; SHA256 e1c0ef22bf14fd50c366f827192990d9727862e58f77b4f30f93053a30937a08.
- Disassembled generated ARM instructions with LLVM to check encoding.
- No physical device testing. The restricted instruction interpreter is not a full device emulator; it cannot establish the correctness of kernel dispatch, hardware behavior, all alternate FM paths, or bootability. Existing presets or the UI may still display non-allowlisted values, even when known tuning calls are denied. RF auto-search is disabled in this prototype, not replaced with a scan.

## Developer-only build (not a release)

```sh
python radio/build_experimental.py original_full.pac experimental.pac --experimental
python pac_inspect.py experimental.pac
```

The generator refuses an input that does not match the exact source hash or an existing output file. Do not use on other firmware editions.

## Remaining release gates

Validate all firmware ABI/tuner paths, startup and stored station UI, headset and engineering controls, timed playback, and normal call/audio operation on a recoverable physical V2000. Verify frequencies are restricted on the actual hardware before marking any release final.
