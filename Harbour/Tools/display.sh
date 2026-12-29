#!/bin/bash
set -eu
# Fullscreen requests use the current mode's backing pixels. On a notched
# Mac, the Metal surface stops below the top strip reserved by macOS.
osascript -l JavaScript -e 'ObjC.import("CoreGraphics")
ObjC.import("AppKit")
function run(args) {
  const mode = $.CGDisplayCopyDisplayMode($.CGMainDisplayID())
  const width = $.CGDisplayModeGetPixelWidth(mode)
  let height = $.CGDisplayModeGetPixelHeight(mode)
  const screen = $.NSScreen.screens.objectAtIndex(0)
  if (args[0] === "drawable" && screen.safeAreaInsets.top > 0) {
    const full = screen.frame, visible = screen.visibleFrame
    const topInset = full.origin.y + full.size.height - visible.origin.y - visible.size.height
    height -= Math.round(Math.max(topInset, screen.safeAreaInsets.top) * screen.backingScaleFactor)
  }
  return width + "x" + height
}' "${1:-mode}"
