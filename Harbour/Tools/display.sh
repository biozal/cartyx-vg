#!/bin/bash
set -eu
# Fullscreen requests use the current mode's backing pixels. On a notched
# Mac, the Metal surface stops below the top strip reserved by macOS.
osascript -l JavaScript -e 'ObjC.import("CoreGraphics")
ObjC.import("AppKit")
function run(args) {
  if (args[0] === "laptop") {
    const screens = []
    for (let i=0;i<$.NSScreen.screens.count;i++) {
      const s = $.NSScreen.screens.objectAtIndex(i)
      const id = ObjC.unwrap(s.deviceDescription.objectForKey("NSScreenNumber"))
      const origin = $.CGDisplayBounds(id).origin
      screens.push({id, x:origin.x, y:origin.y, scale:s.backingScaleFactor, inset:s.safeAreaInsets.top})
    }
    const panel = screens.find(s=>$.CGDisplayIsBuiltin(s.id))
    if (!panel) throw new Error("Open the laptop display to use --laptop.")
    // Slate measures offsets between adjacent displays in backing pixels,
    // starting at the left or top screen, relative to the primary display.
    function position(axis) {
      let ordered = screens.slice().sort((a,b)=>a[axis]-b[axis])
      let at=0
      for (let i=0;i<ordered.length;i++) {
        if (i) at+=(ordered[i][axis]-ordered[i-1][axis])*ordered[i-1].scale
        ordered[i].at=at
      }
      return Math.round(panel.at-screens[0].at)
    }
    const mode = $.CGDisplayCopyDisplayMode(panel.id)
    const size = $.CGDisplayModeGetPixelWidth(mode)+"x"+$.CGDisplayModeGetPixelHeight(mode)
    return [size,position("x")+8,position("y")+Math.round(panel.inset*panel.scale)+8].join(" ")
  }
  const mode = $.CGDisplayCopyDisplayMode($.CGMainDisplayID())
  const width = $.CGDisplayModeGetPixelWidth(mode)
  let height = $.CGDisplayModeGetPixelHeight(mode)
  const screen = $.NSScreen.screens.objectAtIndex(0)
  if (args[0] === "half") {
    const scale = screen.backingScaleFactor
    const full = screen.frame, visible = screen.visibleFrame
    // With -enablehighdpi, Unreal macOS -ResX/-ResY expect backing pixels (2x logical points on Retina)!
    const topInset = Math.round((full.origin.y + full.size.height - visible.origin.y - visible.size.height) * scale)
    const w = Math.floor((visible.size.width * scale) / 2)
    const h = Math.floor(visible.size.height * scale) - 56
    return [w + "x" + h, Math.round(visible.origin.x * scale), Math.max(0, topInset)].join(" ")
  }
  if (args[0] === "drawable" && screen.safeAreaInsets.top > 0) {
    const full = screen.frame, visible = screen.visibleFrame
    const topInset = full.origin.y + full.size.height - visible.origin.y - visible.size.height
    height -= Math.round(Math.max(topInset, screen.safeAreaInsets.top) * screen.backingScaleFactor)
  }
  return width + "x" + height
}' "${1:-mode}"
