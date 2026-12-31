// Crisp nearest-neighbor 8-frame gait synthesis and HD-2D secondary motion
// (grounded 1px walk / 2px run vertical bounce with 1-frame head follow-through,
// ZERO pixel-distorting face rotation, trailing hair bounce, and travelling cape wave).

const clamp = (v, a, b) => Math.max(a, Math.min(b, v))
const smoothstep = (a, b, x) => {
  const t = clamp((x - a) / (b - a), 0, 1)
  return t * t * (3 - 2 * t)
}

// Grounded Octopath/HD-2D 8-frame stride curves (in 272px tile pixels):
// Walk: subtle 1px rise/fall so the character never bounces like a trampoline.
// Run: athletic 2px weight-load & airborne flight lift.
export const WALK_BODY_DY = [0.5, 1.2, 0.0, -1.0, 0.5, 1.2, 0.0, -1.0]
export const RUN_BODY_DY = [0.0, 2.0, -0.5, -2.5, 0.0, 2.0, -0.5, -2.5]

// 1-frame lagged head vertical elasticity (crisp integer-scale vertical bob, ZERO rotation!).
export const WALK_HEAD_LAG_Y = [-0.5, 0.5, 0.5, -0.5, -0.5, 0.5, 0.5, -0.5]
export const RUN_HEAD_LAG_Y = [-1.0, 1.2, 1.0, -1.5, -1.0, 1.2, 1.0, -1.5]

// Synthesize an animated 272x272 tile from a registered source tile in `src`
// with grounded HD-2D bounce, crisp upright head follow-through, trailing hair
// bounce, and overlapping cape/cloak cloth wave.
export function animateTile(src, srcFrame, dst, dstFrame, {
  cols = 4,
  size = 272,
  dir = 1,       // 0=front, 1=side (facing right), 2=rear
  step = 0,      // 0..7 in the 8-frame gait cycle
  run = false,
  headY = 92,    // neck pivot Y in 272px tile
  hipY = 154,    // waist/hip Y in 272px tile
  soleY = 228,   // floor sole Y in 272px tile
  hasCape = true,
  hasHair = true,
  isResident = false
} = {}) {
  const sx0 = (srcFrame % cols) * size
  const sy0 = Math.floor(srcFrame / cols) * size
  const dx0 = (dstFrame % cols) * size
  const dy0 = Math.floor(dstFrame / cols) * size
  const cx = size / 2
  const odd = (step & 1) === 1
  const phase = step * Math.PI / 2 // 2 full vertical cycles per 8 frames
  const stridePhase = step * Math.PI / 4 // 1 full L/R cycle per 8 frames

  const bodyDy = (run ? RUN_BODY_DY[step] : WALK_BODY_DY[step]) * (isResident ? 0.85 : 1.0)
  const effBodyDy = odd ? bodyDy : bodyDy * 0.4
  const headLagY = (run ? RUN_HEAD_LAG_Y[step] : WALK_HEAD_LAG_Y[step]) * (isResident ? 0.85 : 1.0)
  // Subtle forward head lead (1px) on sprint drive frames — NO rotation!
  const headLeadX = (dir === 1 && run && (step % 4 === 2 || step % 4 === 3)) ? 1.0 : 0.0

  // Distinct odd-frame leg progression for companions/residents (down/absorb vs high/push-off)
  const pushOff = (step % 4) === 3
  const legShear = odd && dir === 1
    ? (run ? (pushOff ? 0.065 : -0.048) : (pushOff ? 0.036 : -0.028))
    : 0
  const legStretch = odd
    ? (run ? (pushOff ? 1.036 : 0.968) : (pushOff ? 1.018 : 0.984))
    : 1.0
  const lean = dir === 1 && run ? (pushOff ? 0.036 : 0.018) : 0

  const a = src.data, b = dst.data
  const sw = src.width, dw = dst.width

  for (let y = 0; y < size; y++) {
    for (let x = 0; x < size; x++) {
      let ux = x
      let uy = y - effBodyDy

      if (y > hipY) {
        const legT = smoothstep(hipY, soleY, y)
        const groundPin = run && pushOff ? 0.25 : 0.88
        uy = y - effBodyDy * (1 - legT * groundPin)
        if (odd) {
          uy = hipY + (uy - hipY) / legStretch
          ux -= (uy - hipY) * legShear * legT
        }
      }

      if (lean !== 0 && uy < hipY) {
        const torsoT = smoothstep(hipY + 8, headY, uy)
        ux -= (hipY - uy) * lean * torsoT
      }

      // Crisp upright head follow-through (vertical lag + 1px run lead; ZERO face rotation!)
      const wHead = smoothstep(headY + 8, headY - 6, uy)
      if (wHead > 0) {
        uy -= headLagY * wHead
        ux -= headLeadX * wHead
      }

      // Overlapping trailing hair bounce & wind sweep while running (1.5 frames behind torso)
      if (hasHair && run) {
        if (dir === 1) {
          const backHair = smoothstep(cx - 2, cx - 18, ux) * smoothstep(headY + 34, headY - 6, uy) * smoothstep(headY - 56, headY - 30, uy)
          if (backHair > 0.01) {
            const dist = Math.hypot(ux - cx, uy - (headY - 22))
            const hPhase = phase - 1.25 - dist * 0.08
            ux += (2.4 + 2.4 * Math.sin(hPhase)) * backHair
            uy -= (2.4 * Math.cos(hPhase) - 1.0) * backHair
          }
        } else {
          const sideDist = Math.abs(ux - cx)
          const outerHair = smoothstep(10, 26, sideDist) * smoothstep(headY + 26, headY - 8, uy) * smoothstep(headY - 56, headY - 24, uy)
          if (outerHair > 0.01) {
            const hPhase = phase - 1.2 - sideDist * 0.07
            ux -= (Math.sin(stridePhase - 0.9) * 2.0 + Math.sign(ux - cx) * 1.2 * Math.sin(hPhase)) * outerHair
            uy -= (2.0 * Math.cos(hPhase) - 0.8) * outerHair
          }
        }
      }

      // Overlapping travelling cape / cloak / coat-tail wave (anchored cleanly at shoulders)
      if (hasCape) {
        const belowCollar = smoothstep(headY + 4, headY + 36, uy) * smoothstep(soleY - 6, soleY - 32, uy)
        if (belowCollar > 0.01) {
          const dist = Math.hypot(ux - cx, uy - (headY + 6))
          const amp = run ? 1.0 : 0.30
          if (dir === 1) {
            const trailMask = smoothstep(cx + 2, cx - 22, ux) * belowCollar
            if (trailMask > 0.01) {
              const wPhase = phase - 1.0 - dist * 0.075
              ux += (3.0 + 4.2 * Math.sin(wPhase)) * trailMask * amp
              uy += (1.6 + 2.6 * Math.cos(wPhase)) * trailMask * amp
            }
          } else {
            const edgeMask = smoothstep(14, 38, Math.abs(ux - cx)) * belowCollar
            const lowerHem = smoothstep(hipY + 8, soleY - 24, uy) * smoothstep(soleY - 8, soleY - 28, uy)
            const capeMask = Math.max(edgeMask, lowerHem * 0.6)
            if (capeMask > 0.01) {
              const wPhase = phase - 1.0 - dist * 0.068
              const sign = ux >= cx ? 1 : -1
              ux -= (sign * (1.6 + 2.0 * Math.sin(wPhase)) + 2.0 * Math.sin(stridePhase - dist * 0.04)) * capeMask * amp
              uy += (1.4 + 2.0 * Math.cos(wPhase)) * capeMask * amp
            }
          }
        }
      }

      const ix = Math.round(ux), iy = Math.round(uy)
      if (ix < 0 || ix >= size || iy < 0 || iy >= size) continue
      const si = ((sy0 + iy) * sw + sx0 + ix) * 4
      if (a[si + 3] < 136) continue
      const di = ((dy0 + y) * dw + dx0 + x) * 4
      b[di] = a[si]
      b[di + 1] = a[si + 1]
      b[di + 2] = a[si + 2]
      b[di + 3] = a[si + 3]
    }
  }
}
