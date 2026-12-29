# Cartyx - Name We Carry

[Create a character](PartnerIdentity.png) · [Long Wharf](BostonStart.png) · [King Street](BostonSquare.png) · [The Crown and Anchor](BostonTavern.png)

These stills show the opening in Unreal Engine 5.9 at 3456 × 2168 on the Mac display. The test character is Rowan, a level 1 Ranger. [Launch instructions and controls](../../README.md)

## Animated streets

[Long Wharf with the new crew](Traffic.png) · [Timing record](Traffic.json)

The four-person party reached the coach yard after 48.74 seconds on the game clock. The 55-second sample averaged **56.6 FPS** at 3456 × 2168, 100% resolution, hardware Lumen and Boston Performance. Mean GPU time was 17.25 ms and the 95th percentile frame took 19.67 ms. This version walks along the near side of the dock and runs through Market Row and King Street, so the camera path and timing differ from the earlier walks. Use `./"Benchmark Name We Carry.command"` from Harbour to repeat this route.

## Earlier walking benchmark

A 55-second test moved the player, guide and both children from Long Wharf to the coach yard. The party went around the well and passed the printing office. Each run used Metal SM6, hardware Lumen and Boston Performance, with fullscreen output at 3456 × 2168, 100% screen percentage and dynamic resolution disabled. The captures used Unreal Editor in game mode.

| Test | Average FPS | Mean GPU time | 95th percentile frame time |
| --- | ---: | ---: | ---: |
| Original walking test | 58.4 | 16.73 ms | 18.77 ms |
| Hiding distant sets and lights | 57.2 | 17.12 ms | 19.35 ms |
| Final build | 57.8 | 16.90 ms | 18.90 ms |

Each row represents a single run. The extra visibility code showed no measurable benefit in this comparison and was removed. At 60 FPS the frame budget is 16.67 ms. The GPU accounts for most of the frame time. The original measurement preceded a change to the layout of the Slate interface and the timing of the automated controls. [Timing records](Walk.json)

[The original stationary wharf comparison](../../README.md#boston-wharf-preview) uses a different camera path and workload.
