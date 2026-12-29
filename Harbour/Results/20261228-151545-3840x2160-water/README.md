# Echor harbour water comparison

Open index.html for the interactive comparison. The two levels share the same fixed camera and set. The custom version uses M_HarbourTide and its own subdivided mesh. The plugin version uses a Water Body Lake, Water Zone, ten Gerstner waves and a material instance derived from Water_Material_Lake.

## Mac measurements

Apple M5 Max, Unreal 5.9 Development, Metal SM6, 3840 × 2160 fullscreen at 100% scale. Each configuration ran once for ten seconds after warmup. Results apply to the staged harbour scene. The captures show a single moment in the animation.

| Water | Hardware ray tracing | Average FPS | Mean GPU time | 95th percentile frame |
|---|---|---:|---:|---:|
| Custom | On | 45.9 | 21.31 ms | 23.50 ms |
| Water plugin | On | 42.9 | 22.85 ms | 24.77 ms |
| Custom | Off | 46.8 | 21.28 ms | 23.50 ms |
| Water plugin | Off | 43.7 | 22.72 ms | 24.46 ms |

The plugin scene used about 1.5 ms more GPU time per frame in this comparison. Both versions exceeded the 16.67 ms budget for 60 FPS. The plugin breaks up the castle lights into broader reflections, but the water near the dock looks darker and loses the custom foam and glints beside the posts. Those effects would need separate art direction in the plugin version.

The four .perf.json files hold raw timings. See render-paths.txt for renderer and resolution checks. To repeat, close any running preview and run Compare Water.command from the Harbour folder.
