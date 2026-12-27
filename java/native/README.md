# Experimental Java integer execution prototype — NOT a flashable release

Independent original C interpreter core. Executes a small subset of JVM integer bytecode, with no heap and no external symbols on the tested x86 host build. A Python host harness extracts a static no-argument int-returning method from a JAR and invokes the core. It is not a complete Java VM or MIDlet implementation.

## Reproduce
```sh
cd java/native
gcc -std=c11 -Wall -Wextra -Werror -O2 -fsanitize=undefined test_vm.c -o test_vm
./test_vm
gcc -std=c11 -Wall -Wextra -Werror -O2 -shared -fPIC v2000_vm.c -o libv2000vm.so
python3 -m unittest -v test_jar_demo
python3 probe_target.py /path/to/exact-full-baseline.pac
```

Results: 11 C assertions and 3 host harness tests passed, including genuine class bytes in a compressed JAR returning 42. No device execution. No complete bytecode verifier, no object model, no method calls, no Java class library, no MIDP lifecycle, no UI or device JAR installation. Do not treat this as a sandbox for untrusted apps.

## Target
The exact supplied baseline passes 9 static API-byte checks and has five all-zero ranges totaling 265816 bytes, largest 147200. These are only possible caves, not validated safe code locations; previous FM patch occupies part of the first. Report is pinned to the source SHA and refuses other PACs. ARM cross compiler not available in current build environment, so compiled core is x86 host only.

Candidate upstream for a fuller CLDC VM: https://github.com/orenskl/pico-jvm (README reports ~270 KB flash and 18 KB RAM excluding heap, CLDC 1.1; built for Pico/Linux, not MOCOR, no MIDP UI). Its CMake build needs JDK 8 and its native platform adaptation; the full source checkout was not available in this environment. No upstream code copied here. MOCOR address hypotheses informed by https://github.com/ASDFG0537701349/mocor-native-suite/blob/master/skill/references/firmware_map.md, verified here only as matching target bytes.

Next steps: select an appropriately licensed full CLDC VM; port allocator, file IO, timers, keypad, rendering; implement or port MIDP and JAR management; determine safe executable memory placement; verify offline network policy, preserve FM allowlist, then hardware-test before any release. No new PAC was generated.
