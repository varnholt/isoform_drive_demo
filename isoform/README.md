# Scenes for isoform

[isoform](https://github.com/varnholt/isoform) is the modelling tool the scene started in; use version 0.5.0 or later.

| File | What it is |
| --- | --- |
| `drive.isoform` | **used by the build**: the car in parts, the driver, a cut-open tunnel. The build reads only the group "Driver" |
| `driver_only.isoform` | the driver alone, handy for working on the figure; copy changes over to `drive.isoform` |
| `autobahn_tunnel.isoform` | the original scene |
| `autobahn_tunnel_breakdown.isoform` | the scene taken apart into named objects |
| `camera_tour.isoform` | the original scene with an early camera path around the car |
| `library/` | isoform's shapes and materials as they were when the scenes were made (commit fe6b39a), in case a later version changes them. The scenes need `sports_car` and `road_tunnel` from it |
| `converters/` | the scripts that first turned the picture code into isoform scenes, with the picture code of that day. **History, not maintained:** they contain paths of the computer they were made on, and the scenes above are the originals now |

The driver: only ellipsoids that are not turned, capsules and mirroring. Roughness decides the material: below 0.1
glossy black, below 0.4 satin black, otherwise cloth.
