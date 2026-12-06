# Universe rebuild — implementation notes

The current published v0.9.0 is preserved. The rebuild branch does not publish releases. The goal is one spatial renderer rather than adding independent view modes.

## Source-level references (architecture only, no copied code)

- [Celestia Observer](https://github.com/CelestiaProject/Celestia/blob/14e0a1483264d3d5e0b835d106e2e5f36f99c40e/src/celengine/observer.h): observer-local versus universal coordinates, selectable reference frames and target-relative travel. GPL-2.0 source is not incorporated.
- [Celestia Universe](https://github.com/CelestiaProject/Celestia/blob/14e0a1483264d3d5e0b835d106e2e5f36f99c40e/src/celengine/universe.h): object selection and spatial queries separate from observer.
- [OpenSpace SceneGraphNode](https://github.com/OpenSpace/OpenSpace/blob/c6f67af45efc279b6d21098cc76d2a14f726b92a/include/openspace/scene/scenegraphnode.h): double world transforms, parent/child hierarchy and independent renderables.
- [OpenSpace OrbitalNavigator](https://github.com/OpenSpace/OpenSpace/blob/c6f67af45efc279b6d21098cc76d2a14f726b92a/include/openspace/navigation/orbitalnavigator/orbitalnavigator.h): anchor versus aim, minimum surface distance and camera motion.
- [OpenSpace RenderableGlobe](https://github.com/OpenSpace/OpenSpace/blob/c6f67af45efc279b6d21098cc76d2a14f726b92a/modules/globebrowsing/src/renderableglobe.h): tiled ellipsoid with chunked LOD, layer management and camera-relative local tile rendering.

## First implementation

New independent OpenGL 3.3 viewport renders the Sun, Earth and Moon in one Sun-centered J2000 snapshot with physical radii and center separations. Other planetary system barycenters are clearly labeled markers, not planet centers or meshes. Earth and lunar images are externally supplied NASA mosaics; the Sun is an untextured emissive sphere. Earth uses approximate GMST, Moon uses DE440 when available. Double camera-relative subtraction precedes float conversion. Shared logarithmic fragment depth and a common normalized perspective projection are used. Camera target selection, orbit and bounded zoom operate in the same scene. Legacy views and the auxiliary coordinate navigator are retained untouched.

Run `CelestialAtlas --explore --texture <NASA Earth PNG> --moon-texture <NASA Moon JPEG>`; use `--utc` and `--explorer-focus 399|301|10`. Kernel resolution follows the legacy package. The new viewport is an explicit experimental option, not the default application.

## Acceptance gates

- CI must compile both platforms and preserve legacy numerical and actual-render regressions.
- Linux Mesa must capture real Earth and Moon GPU frames and validate visible texture variation, source metadata and physical-scale flags.
- No new release until verified builds and human visual review, continuous navigation, and content coverage meet agreed standards. Pixel checks are regression checks, not a visual-quality certification.

## Outstanding

Real planet-center kernels/texture manifests for all planets, accurate Earth rotation, camera flight/interpolation and collision handling, time playback, scene picking, GPU star catalog, physical atmospheres/rings, tile LOD, assets UI, Windows physical GPU validation. No fabricated stellar background or planetary textures. No performance target is claimed without benchmark data.

## Second vertical slice

A three-stage retreat/translate/approach camera flight uses smoothstep and logarithmic distance interpolation. It follows the destination in the current snapshot; manual orbit/zoom is disabled during the 2.6-second transition. This is UI navigation, not physical travel or general collision avoidance. Mercury uses the actual center (199) rather than barycenter 1, IAU_MERCURY to J2000 via NAIF pck00011.tpc, mean-radius sphere and the MESSENGER MDIS enhanced-color global mosaic (USGS source, Wikimedia public-domain derivative, SHA-256 provenance). Other planets still use system barycenter markers. The optional PCK and texture must be supplied; no synthetic substitute is labeled observation. CI now requires the real Mercury capture as well as Earth and Moon. The main branch is unchanged. Run with --mercury-texture path after downloading via scripts/fetch_mercury.py and placing pck00011.tpc in the kernel directory.
