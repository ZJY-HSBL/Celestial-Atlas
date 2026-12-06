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
