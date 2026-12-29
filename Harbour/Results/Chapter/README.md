# Cartyx - Name We Carry

[Create a character](PartnerIdentity.png) · [Long Wharf](BostonStart.png) · [King Street](BostonSquare.png) · [The Crown and Anchor](BostonTavern.png)

These stills show the opening in Unreal Engine 5.9 at 3456 × 2168 on the Mac display. The test character is Rowan, a level 1 Ranger. [Launch instructions and controls](../../README.md)

## Walking benchmark

A 55-second test moved the player, guide and both children from Long Wharf to the coach yard. The party went around the well and passed the printing office. Each run used Metal SM6, hardware Lumen and Boston Performance, with fullscreen output at 3456 × 2168, 100% screen percentage and dynamic resolution disabled. The captures used Unreal Editor in game mode.

| Test | Average FPS | Mean GPU time | 95th percentile frame time |
| --- | ---: | ---: | ---: |
| Original walking test | 58.4 | 16.73 ms | 18.77 ms |
| Hiding distant sets and lights | 57.2 | 17.12 ms | 19.35 ms |
| Final build | 57.8 | 16.90 ms | 18.90 ms |

Each row represents a single run. The extra visibility code showed no measurable benefit in this comparison and was removed. At 60 FPS the frame budget is 16.67 ms. The GPU accounts for most of the frame time. The original measurement preceded a change to the layout of the Slate interface and the timing of the automated controls. [Timing records](Walk.json)

Run `./"Benchmark Name We Carry.command"` from Harbour to repeat the walk. [The original stationary wharf comparison](../../README.md#boston-wharf-preview) uses a different camera path and workload.
