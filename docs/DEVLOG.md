# Development log / 开发日志

## Universe Core — increment 1

- Added a validated, immutable-after-construction geometric J2000 position snapshot with NAIF body identifiers, explicit origin and TDB epoch, double-precision relative coordinates and camera-relative render coordinate conversion.
- Added generic CSPICE target/observer position and velocity queries; errors leave the output unchanged.
- Routed shared Earth–Moon physical sunlight vectors through the snapshot; retained original position scale, texture and lunar attitude pipeline.
- Fixed automatic overview-camera yaw, pitch and zoom resets on successive ephemeris updates. Reframe explicitly on overview selection, first valid sample or distance-scale change.
- Added core tests for origin, inverse/relative positions, precision, axes, invalid input, missing targets and uninitialized provider; extended real CSPICE tests for legacy agreement, inverse states, a Mars barycenter, unavailable targets and recovery.
- Existing three display modes remain unchanged. No claim of eight-planet rendering, full camera migration, precise Earth orientation or Windows GPU verification.
- Validation: GitHub Actions is configured to build the C++ core, Windows CSPICE GUI and Linux real render regression; consult run results before treating the increment as verified.
- Versioning: this increment is targeted at v0.7.1, a foundation for v0.8.0. Published v0.7.0 assets remain immutable.

## v0.8.0 — Solar System Ephemeris Navigator

- v0.7.1 Linux core, Windows CSPICE GUI, Linux real-render and release jobs all passed (run 47639813695).
- Added a ten-object NAIF catalog with a navigation hierarchy and explicit body-center versus system-barycenter distinctions.
- Added atomic all-target CSPICE snapshot sampling at one geometric J2000 epoch, with missing-target failure and no partial output.
- Added a real Qt solar-system navigator with two zoom presets, live simulation time, projected J2000 coordinates and a full XYZ table. Moon symbol is omitted at AU scale; its coordinates remain listed. No fictitious orbits or imagery.
- Fixed stale lunar-frame handling when a position sample fails; shared-space samples must have identical epochs. Updated screenshot provenance version.
- Added catalog and full real-kernel snapshot tests. Existing CI gates v0.8.0 packaging on core, CSPICE Windows and Linux Earth–Moon render verification. The new navigator has not yet received its own pixel regression or Windows GPU test; no claim of full 3D solar-system rendering.

## v0.9.0 — 3D Solar System Navigation

- v0.8.0 successfully passed all jobs and was published (run 47640301682).
- Replaced the fixed XY view with an interactive perspective projection of actual JPL J2000 positions; added double-precision focus-relative camera, depth sorting, marker picking and table-row follow.
- Added explicitly dated 365-day historical paths using 129 ephemeris samples per selected planetary body; no synthetic closed orbit. Missing kernel coverage clears the paths.
- Added camera and missing-kernel tests, actual Qt navigator screenshot CLI and Linux CI capture with provenance. Existing OpenGL globe regression remains mandatory.
- Centralized application version in CMake. Remaining: GPU multi-body textured sphere rendering, precision Earth orientation and real Windows GPU testing. The current 3D navigator renders markers via Qt painter, not textured planets.

## Rebuild / unified universe — first vertical slice (development branch)

Reviewed actual pinned Celestia and OpenSpace observer, scene graph, navigation and globe APIs; see REBUILD.md. Added an independent double-precision SpatialCamera, shared OpenGL 3.3 sphere rendering, real-scale Sun/Earth/Moon geometry, existing NASA texture loading, explicit barycenter markers, a minimal explorer window and a capture CLI. Added camera tests and real GPU Earth/Moon frame regression steps. No new release or changes to main; CI and visual review required. No external source code copied.

## Rebuild — camera flight and Mercury

- First unified-renderer CI passed Linux core, Linux GPU frames, Windows build (run 47647937900); release skipped as intended.
- Added independently tested continuous camera flight, focus-relative interpolation and actual Mercury center/IAU orientation/observed enhanced-color texture. Added a provenance-producing downloader and CI screenshot gate for Mercury. Fixed default cached Moon texture path. Other planets remain barycenter markers; flight is not collision-free free navigation. No release, main remains stable. The new external resource has not been confirmed until CI downloads and validates it.
