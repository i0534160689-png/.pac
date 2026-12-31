# Offline route graph research
The graph in section 6 of the private ILMP map is now structurally decoded.
Verified 9,876 graph tiles, 808,183 nodes, 2,186,890 directed edges, and zero
invalid node references. Nonzero target tile identifiers are one-based;
zero means the current tile. Node flag 1 adds two raw fields.

A freestanding C shortest-path implementation uses caller-allocated memory
and no network or Java. A host-only independent Python route demo provides
a comparison. A real local route test returned 13 nodes and raw cost 707.
This is a graph demonstration: the road access policy, turns, mode-specific
weights, speed and geometry semantics must still be verified before driving use.
The C implementation rescans a tile for each expanded node, so on-device
performance is not yet established. A capacity of 4096 requires about
128 KiB for records/heap/hash, plus path storage and stack.

The supplied PAC was inspected: the UserImg contains file manager, menu and
AGPS-related strings but no identified ILMP, israel.map, bus.dat or cells.bin
reader. Strings alone do not establish callable function addresses, proper
display hooks or physical GPS support. No verified menu entry ABI or
firmware SD file adapter is available yet. No firmware binary was altered
in this step and the existing experimental FM PAC is not a navigation build.

Run: make test
Real-map verification (private data not distributed):
  python3 test_map_graph.py --real /path/to/user-map-archive.zip
  python3 test_map_route.py --real /path/to/user-map-archive.zip
