# Offline navigation research – January 1, 2027
This is a portable C reader, **not a flashable firmware upgrade**.
No Java and no network calls. The intended storage is the original SD map file.
The map reader uses a random-access callback; a firmware-specific SD filesystem
adapter is still required. The geometry reader uses a 256-byte buffer and
streams vertices to a callback; no heap allocation is needed.

Verified on the privately provided israel.map:
- All 110,959 descriptors in 13 tiled sections matched independent parsing.
- All 77,612 geometry tiles in sections 1–4 decoded to their exact payload ends.
- Tests for valid/missing/corrupt tiles, coordinate lookup and malformed geometry pass.
- The feature-type semantics, labeling and geographic coordinate units still
  need validation. Route graph, pathfinding, menu button, display driver and
  GPS integration are not implemented or verified.
- The existing experimental FM-restricted PAC is unchanged.

Run from maps/ on Linux: make test
For the privately supplied map archive:
  python3 test_map_tiles.py --real /path/to/archive.zip
  python3 test_map_geometry.py --real /path/to/archive.zip

The original map data and firmware binaries are not included in this source update.
