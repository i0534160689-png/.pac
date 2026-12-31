# Offline map data reader (experimental)
The ZIP supplied on 2027-01-01 contains exactly three data files:
- israel.map — ILMP v1, 156923878 bytes, 18 sections; includes OpenStreetMap attribution (ODbL), dated 2026-11-04, and navigation/voice-related sections.
- Bus/bus.dat — ILBS v1, 17176974 bytes, 12 sections.
- Maps/cells.bin — UCL1, 338224 bytes; 622 directory groups, header raw count 39746, 2353 sorted fallback location records, header date 20261216.

The original ZIP and binary data are not redistributed in this repository. See data_report.json for hashes and directory metadata.

map_data.c is a portable read-only module. It locates validated ILMP/ILBS sections and performs a binary search of the UCL1 fallback table keyed by MCC/MNC/area. Coordinate values are in microdegrees; the final quality field is exposed raw because its semantics have not been confirmed. This is a coarse network-based estimate, NOT a GPS fix. The remaining contents of the data sections and the individual cell table are not decoded.

## Tests
```sh
cd maps
gcc -std=c11 -Wall -Wextra -Werror -O2 -shared -fPIC -fsanitize=undefined map_data.c -o libmaps.so
python3 -m unittest -v test_map_data
python3 test_map_data.py --real /path/to/supplied.zip
python3 inspect_data.py /path/to/supplied.zip
```
Local host tests passed: five synthetic unit tests, all 18 map sections, all 12 bus sections, and all 2353 UCL1 fallback records matched the supplied archive. The core compiled freestanding on x86 without undefined symbols. MOCOR integration, actual map display, route/search logic, bus timetable decoding, mobile cell acquisition, and hardware verification are still missing.

**No PAC or Java engine is present in the supplied ZIP. It is a data package, not flashable firmware.** No new PAC was created.
