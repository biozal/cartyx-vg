# Wider harbour study
These two Unreal game captures use the same camera and custom water at 3840 × 2160 with hardware ray tracing disabled. They are visual checks. Performance should be measured on each target display.

* harbourCalm.png shows the default water with animated short waves.
* harbourRough.png adds 65 cm of long-wave amplitude out in the channel. The shader caps that contribution near the pier at 28 cm.

The Long swell cm control is in Content/Study/MPC_HarbourTide. The boats and water collision do not respond to the waves.
