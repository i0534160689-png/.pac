# Keypad navigation application core
Implemented native C map viewport and navigation state machine.
- Arrow keys pan; zoom in/out; OK selects start and destination;
  Back clears the route. The caller provides map source and screen callbacks.
- Offline vector map drawing and RGB565 line clipping. The route overlay
  connects graph nodes, not precise road curves. Road classes, street labels,
  turn restrictions, travel modes and GPS are not fully decoded/verified.
- Actual private-map host test simulated a 240x320 screen, panning, route
  selection, zoom and back. All emitted line coordinates were in bounds;
  the example route includes 9 graph nodes (raw cost 486).
- Caller allocates route workspace; no Java, internet or heap required in the core.

Build with make test inside maps/. With the private map archive:
  python3 test_nav_view.py /path/to/archive.zip

This core still requires actual UNIWA firmware adapters: SD filesystem,
key dispatch, display/window lifecycle, menu registration, optional GPS.
Screen geometry and rendering performance on the phone are unverified.
Do not flash a firmware with guessed addresses. No new PAC was built.
