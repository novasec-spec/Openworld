# Performance strategy

## Budgets (provisional; confirmed with measurements in M2)

| Profile | Target hardware | Resolution | Target |
|---|---|---|---|
| Low | GTX 1660 / RX 5600, 16 GB RAM | 1080p, TSR 50–67% | 30 fps stable (33.3 ms) |
| Medium | RTX 2070 / RX 6600 XT | 1080p | 60 fps (16.6 ms) |
| High | RTX 3070 / RX 6800 | 1440p, TSR | 60 fps (16.6 ms) |
| Cinematic | RTX 4080 class | 1440p–4K | Screenshots and trailers; no frame-rate guarantee |

Frame budget for High (16.6 ms): game thread 8 ms (AI 2 ms, Mass 1.5 ms, vehicles 1 ms, gameplay 2 ms, other
1.5 ms), render thread 10 ms, GPU 15 ms. Streaming must never cause a frame over 50 ms.

## Profiles
The profiles map onto the engine scalability groups (`sg.*`). Low disables Lumen (screen-space GI and
reflections), Virtual Shadow Maps and volumetric fog detail, and reduces foliage density and the PCG LOD range.
The exact `DefaultScalability.ini` overrides are written in M2 from measured data, not guessed in advance.

## Tooling
- `stat unit`, `stat gpu`, `stat scenerendering`, and `stat streaming` for checks in the editor.
- Unreal Insights (`-trace=cpu,gpu,frame,bookmark,loadtime,memory`) for investigation.
- CSV profiler captures over a fixed Gauntlet fly-through and drive-through route, compared against budgets in
  CI on the GPU runner (from M2).
- PSO precaching and a bundled PSO cache to avoid shader-compile hitches in packaged builds.

## Design rules
- Tick off by default. Use the significance manager to scale update rates by distance.
- Mass LOD for crowds and traffic, with full actors only near the player.
- World Partition cell size and loading range are tuned with measurements during high-speed driving.
- Nanite for static meshes. Masked foliage is measured before and after enabling Nanite on it.
