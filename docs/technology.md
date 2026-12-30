# Cartyx RPG • Engine options

**Historical comparison from 28 December 2026.** The [playable Boston chapter](../Harbour/README.md#play-the-boston-opening) now uses Unreal Engine 5.9 on macOS. This document records the options considered before the prototype.

The project is a single-player, four-person party RPG set around the Echor Empire's hunt for magic users. The two concept images are independent visual studies.

## What Unity would cost

For an individual making their own game, [Unity's Editor terms, sections 1 and 2.2](https://unity.com/legal/editor-terms-of-service/software) measure finances generated in connection with using Unity over the trailing 12 months. An unrelated salary does not automatically count. A company making its own games counts its aggregate gross revenue and funding. For third-party services, client finances can count. This matters even during a proof of concept.

- Unity Personal is free within the US$200,000 limit. Eligibility is checked on each day of use. The threshold applies across qualifying work and is independent of how much this specific game has sold.
- Above that limit, a solo game developer generally needs one Pro seat. [Unity Pro](https://unity.com/products/unity-pro) lists US$210 per month on an annual commitment, or $2,520 over 12 payments. [Reported annual prepayment](https://devshot.co/blog/unity-pricing) is $2,310. Verify the quote before purchasing. Pricing can change on renewal.
- Unity 6 has no per-install fee or game revenue share under those terms. The cost risk is becoming ineligible for Personal and needing a subscription to continue development.

## Options in alphabetical order

Each option has a route to iOS, Android, macOS, Linux and Windows. Export support, editor support on a Mac, and hardware ray tracing are three different questions. Figures below cover engine licensing for a commercial game, excluding tax, distribution, art services, optional add-ons and development time.

| Option | Commercial terms | Visual tools and development implications |
|---|---|---|
| [Flax](https://docs.flaxengine.com/manual/platforms/index.html) · C# and C++ | [4% above $250,000 per calendar quarter](https://flaxengine.com/licensing/) | [Dynamic indirect light and reflections](https://docs.flaxengine.com/manual/graphics/lighting/gi/realtime.html) use software tracing. Hardware RT would need separate verification. Check the [Mac and iOS source build workflow](https://docs.flaxengine.com/manual/platforms/ios.html) |
| [Godot 4.8](https://docs.godotengine.org/en/4.8/tutorials/rendering/renderers.html) · GDScript or C# | [MIT](https://godotengine.org/license/), free, no royalties | Glimdrath provides existing mobile exports, layered character art and performance tests. [C# mobile exports](https://docs.godotengine.org/en/4.8/tutorials/scripting/c_sharp/index.html) remain experimental. A [community hardware RT add-on](https://godotengine.org/asset-library/asset/5657) requires Vulkan Forward+ and compatible hardware. Test sprite compatibility |
| [MonoGame](https://docs.monogame.net/articles/getting_started/platforms.html) · C# framework | [Open source](https://monogame.net/), no engine subscription or royalty | [Code-first](https://docs.monogame.net/articles/tutorials/building_2d_games/01_what_is_monogame/). Fine control of pixel sampling and rendering. Budget for custom lighting, water, editor tooling and hardware RT integration |
| [Stride](https://doc.stride3d.net/latest/en/manual/platforms/) · C# | [MIT](https://www.stride3d.net/faq/), free, no royalties | 3D engine with shader tools. Game Studio requires Windows for native use. Verify mobile build workflow and hardware RT before counting on them |
| [Unity 6.7 LTS](https://unity.com/blog/unity-6.7-lts-is-now-available) · C# | Personal or paid seat as above | [URP covers the five platforms](https://docs.unity.com/en-us/engine/6000.7/manual/render-pipelines/choose-a-render-pipeline/feature-comparison). HDRP excludes phones. [Surface Cache GI](https://docs.unity.com/en-us/engine/6000.7/manual/lighting-overview/lighting/surface-cache-gi/volume-override-reference) accelerates ray tracing on DX12 only. Other APIs use compute when enabled |
| [Unreal Engine 5](https://www.unrealengine.com/license) · Blueprints and C++ | Standard game terms generally charge 5% on eligible product gross revenue above $1M lifetime, subject to exclusions | [Lumen and hardware RT](https://dev.epicgames.com/documentation/unreal-engine/hardware-ray-tracing-in-unreal-engine) on supported PCs. Vulkan RT on Linux and [hardware Lumen on Mac](https://dev.epicgames.com/documentation/en-us/unreal-engine/macos-development-requirements-for-unreal-engine) are experimental. [Standard mobile renderers](https://dev.epicgames.com/documentation/unreal-engine/rendering-features-reference) need a separate lighting treatment |

## What would distinguish the options in a test

- **Sprite lighting.** Move a lantern past a detailed, animated pixel character. Check for pixel shimmer, flat faces, detached feet and rectangular shadows from transparent pixels. [Unity's Surface Cache GI limits](https://docs.unity.com/en-us/engine/6000.7/manual/lighting-overview/direct-and-indirect-lighting/lightmapping/surface-cache-gi-introduction) specifically mention alpha clipping. The feature produces diffuse light and excludes reflections on water.
- **Water.** Compare the same camera move over ripples, foam, reflected lights and shore contact. Look for swimming highlights and disappearing reflections as the light source leaves the screen.
- **Graphics tiers.** Compare baked lighting and reflection probes against dynamic GI. Verify any hardware acceleration with a GPU capture. Measure an older phone after 30 minutes and record dropped frames, heat, memory and shader stalls. Glimdrath's device notes identify the Galaxy A51 and iPhone 11 as useful comparisons.
- **Solo workload.** Time a change to a PixelLab character layer, an animated material and an SRD reaction prompt, including rebuilds on both phone platforms. Test a real Linux player and the Mac editing workflow.
- **Interpret the comparison carefully.** Glimdrath uses Godot's Mobile renderer with deliberately dark rooms and competitive visibility requirements. Its existing look tells us what that scene achieves. A matched lighting test would separate engine limits from art direction.

No engine builds or benchmarks were run for this comparison.
