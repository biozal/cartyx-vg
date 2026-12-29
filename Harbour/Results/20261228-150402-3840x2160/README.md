# HarbourWater at 3840 × 2160 on Apple M5 Max

Unreal 5.9 Development, Metal SM6. Fullscreen on the main display, 100% resolution, dynamic resolution disabled. Each sample lasted ten seconds after shader warmup. The scene has animated water and idle characters, a fixed camera and no gameplay simulation.

| Hardware ray tracing | Average FPS | Average GPU time | 95th percentile frame |
|---|---:|---:|---:|
| Enabled | 46.4 | 21.06 ms | 23.28 ms |
| Disabled | 47.7 | 20.87 ms | 22.86 ms |

Both runs exceeded the 16.67 ms frame budget for 60 FPS. The difference between these single samples is small. More runs and GPU profiling would be needed to isolate the cost of ray tracing. See render-paths.txt for the runtime state and each .perf.json for timings.
