// Crisp nearest-neighbor 8-frame gait synthesis and secondary motion
// (head bob/pitch, trailing hair bounce, and travelling cape/cloak wave)
// for Cartyx - Name We Carry sprite atlases. Zero alpha blur or ghosting.

const clamp = (v, a, b) => Math.max(a, Math.min(b, v))
const smoothstep = (a, b, x) => {
  const t = clamp((x - a) / (b - a), 0, 1)
  return t * t * (3 - 2 * t)
}

// 8-frame biomechanical stride curves (0=L-Contact, 1=L-Down, 2=L-Pass, 3=L-High,
// 4=R-Contact, 5=R-Down, 6=R-Pass, 7=R-High).
export const RUN_BODY_DY = [0, 3.5, -1.0, -5.0, 0, 3.5, -1.0, -5.0]
export const WALK_BODY_DY = [0, 1.8, -1.2, -2.6, 0, 1.8, -1.2, -2.6]

// Phase-lagged head vertical offset (lags torso bounce by ~1/8 cycle).
export const RUN_HEAD_LAG_Y = [-2.0, 2.4, 1.6, -2.6, -2.0, 2.4, 1.6, -2.6]
export const WALK_HEAD_LAG_Y = [-0.6, 1.0, 0.5, -1.0, -0.6, 1.0, 0.5, -1.0]

// Head pitch (side view) and roll/sway (front & rear views) in degrees.
export const RUN_HEAD_PITCH = [-1.8, -5.2, -1.5, 3.2, -1.8, -5.2, -1.5, 3.2]
export const WALK_HEAD_PITCH = [-0.7, -1.9, -0.5, 1.2, -0.7, -1.9, -0.5, 1.2]
export const RUN_HEAD_ROLL = [-2.4, -3.2, -0.8, 1.5, 2.4, 3.2, 0.8, -1.5]
export const WALK_HEAD_ROLL = [-0.9, -1.2, -0.3, 0.6, 0.9, 1.2, 0.3, -0.6]
export const RUN_HEAD_SWAY_X = [-2.0, -2.6, -0.9, 1.1, 2.0, 2.6, 0.9, -1.1]
export const WALK_HEAD_SWAY_X = [-0.7, -1.0, -0.3, 0.4, 0.7, 1.0, 0.3, -0.4]

// Rotate a 64x64 registered head tile crisply around its neck socket (headX, headY)
// without blurring pixels, so NPC heads visibly bob and pitch while running/walking.
export function tiltHeadTile(src, angleDeg, dy = 0, dx = 0, pivotX = 32, pivotY = 47) {
  if (Math.abs(angleDeg) < 0.05 && Math.abs(dy) < 0.1 && Math.abs(dx) < 0.1) return src
  const out = new src.constructor({width: src.width, height: src.height})
  const rad = angleDeg * Math.PI / 180
  const c = Math.cos(rad), s = Math.sin(rad)
  const w = src.width, h = src.height
  const a = src.data, b = out.data
  for (let y = 0; y < h; y++) {
    for (let x = 0; x < w; x++) {
      // Keep the lowest throat peg pixels anchored so the neck never separates.
      const blend = smoothstep(pivotY + 6, pivotY - 4, y)
      const rx = (x - dx * blend) - pivotX
      const ry = (y - dy * blend) - pivotY
      const localRad = rad * blend
      const lc = blend === 1 ? c : Math.cos(localRad)
      const ls = blend === 1 ? s : Math.sin(localRad)
      const sx = Math.round(pivotX + rx * lc + ry * ls)
      const sy = Math.round(pivotY - rx * ls + ry * lc)
      if (sx < 0 || sx >= w || sy < 0 || sy >= h) continue
      const si = (sy * w + sx) * 4
      if (a[si + 3] < 128) continue
      const di = (y * w + x) * 4
      b[di] = a[si]; b[di + 1] = a[si + 1]; b[di + 2] = a[si + 2]; b[di + 3] = a[si + 3]
    }
  }
  return out
}

// Synthesize an animated 272x272 tile from a registered source tile in `src`
// with anatomical stride interpolation (for odd in-between frames), real-life
// running head pitch/bob, trailing hair bounce, and travelling cape/cloak wave.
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
  // For even frames, the source art already includes some contact/passing bounce;
  // apply delta bounce so we don't double-bounce key frames while giving odd frames full curve.
  const effBodyDy = odd ? bodyDy : bodyDy * 0.45
  const lean = dir === 1
    ? (run ? (odd ? (step % 4 === 3 ? 0.048 : 0.032) : 0.015) : (odd ? 0.016 : 0.0))
    : 0
  const headLagY = (run ? RUN_HEAD_LAG_Y[step] : WALK_HEAD_LAG_Y[step]) * (isResident ? 0.9 : 1.0)
  const headAngle = (dir === 1
    ? (run ? RUN_HEAD_PITCH[step] : WALK_HEAD_PITCH[step])
    : (run ? RUN_HEAD_ROLL[step] : WALK_HEAD_ROLL[step])) * Math.PI / 180
  const headSwayX = dir === 1 ? 0 : (run ? RUN_HEAD_SWAY_X[step] : WALK_HEAD_SWAY_X[step])

  // Odd-frame lower-body stride progression so 8 frames show smooth leg & hip motion.
  const pushOff = (step % 4) === 3
  const absorb = (step % 4) === 1
  const legShear = odd && dir === 1
    ? (run ? (pushOff ? 0.055 : -0.042) : (pushOff ? 0.028 : -0.022))
    : 0
  const legStretch = odd
    ? (run ? (pushOff ? 1.032 : 0.972) : (pushOff ? 1.015 : 0.986))
    : 1.0

  const a = src.data, b = dst.data
  const sw = src.width, dw = dst.width

  for (let y = 0; y < size; y++) {
    for (let x = 0; x < size; x++) {
      // Base coordinates relative to character center and floor
      let ux = x
      let uy = y - effBodyDy

      // Keep feet grounded during stance absorb, allow slight flight lift on run push-off
      if (y > hipY) {
        const legT = smoothstep(hipY, soleY, y)
        const groundPin = run && pushOff ? 0.35 : 0.85
        uy = y - effBodyDy * (1 - legT * groundPin)
        // Subtle knee-bend compression / push-off extension on odd frames
        if (odd) {
          uy = hipY + (uy - hipY) / legStretch
          ux -= (uy - hipY) * legShear * legT
        }
      }

      // Upper-body forward running lean pivoted at the waist
      if (lean !== 0 && uy < hipY) {
        const torsoT = smoothstep(hipY + 8, headY, uy)
        ux -= (hipY - uy) * lean * torsoT
      }

      // Head bob, pitch (side view), and sway/roll (front & rear views)
      const wHead = smoothstep(headY + 9, headY - 7, uy)
      if (wHead > 0) {
        const localAngle = headAngle * wHead
        const c = Math.cos(localAngle), s = Math.sin(localAngle)
        const rx = (ux - headSwayX * wHead) - cx
        const ry = (uy - headLagY * wHead) - headY
        ux = cx + rx * c + ry * s
        uy = headY - rx * s + ry * c
      }

      // Trailing hair bounce & wind sweep while running (strictly anchored at forehead/crown)
      if (hasHair && run) {
        if (dir === 1) {
          // Behind the ear/crown on side view (character faces +X right, hair trails -X left)
          const backHair = smoothstep(cx - 1, cx - 18, ux) * smoothstep(headY + 34, headY - 6, uy) * smoothstep(headY - 56, headY - 30, uy)
          if (backHair > 0.01) {
            const dist = Math.hypot(ux - cx, uy - (headY - 22))
            const hPhase = phase - 1.15 - dist * 0.085
            const sweepX = -(2.4 + 2.6 * Math.sin(hPhase)) * backHair
            const bounceY = (2.6 * Math.cos(hPhase) - 1.3) * backHair
            ux -= sweepX
            uy -= bounceY
          }
        } else {
          // Outer hair locks on front & rear views
          const sideDist = Math.abs(ux - cx)
          const outerHair = smoothstep(10, 26, sideDist) * smoothstep(headY + 26, headY - 8, uy) * smoothstep(headY - 56, headY - 24, uy)
          if (outerHair > 0.01) {
            const hPhase = phase - 1.1 - sideDist * 0.07
            const sway = (Math.sin(stridePhase - 0.8) * 2.4 + Math.sign(ux - cx) * 1.4 * Math.sin(hPhase)) * outerHair
            const lift = (2.2 * Math.cos(hPhase) - 1.0) * outerHair
            ux -= sway
            uy -= lift
          }
        }
      }

      // Travelling cloak / cape / coat-tail billow wave (anchored at shoulders headY+4)
      if (hasCape) {
        const belowCollar = smoothstep(headY + 4, headY + 36, uy) * smoothstep(soleY - 6, soleY - 32, uy)
        if (belowCollar > 0.01) {
          const dist = Math.hypot(ux - cx, uy - (headY + 6))
          const amp = run ? 1.0 : 0.34
          if (dir === 1) {
            // Trailing behind torso (-X side of character facing right)
            const trailMask = smoothstep(cx + 2, cx - 22, ux) * belowCollar
            if (trailMask > 0.01) {
              const wPhase = phase - dist * 0.075
              const dx = -(3.2 + 4.4 * Math.sin(wPhase)) * trailMask * amp
              const dy = -(1.8 + 2.8 * Math.cos(wPhase)) * trailMask * amp
              ux -= dx
              uy -= dy
            }
          } else {
            // Billowing outward flare & side-to-side wave on front & rear views
            const edgeMask = smoothstep(14, 38, Math.abs(ux - cx)) * belowCollar
            const lowerHem = smoothstep(hipY + 8, soleY - 24, uy) * smoothstep(soleY - 8, soleY - 28, uy)
            const capeMask = Math.max(edgeMask, lowerHem * 0.65)
            if (capeMask > 0.01) {
              const wPhase = phase - dist * 0.068
              const sign = ux >= cx ? 1 : -1
              const dx = (sign * (1.8 + 2.2 * Math.sin(wPhase)) + 2.2 * Math.sin(stridePhase - dist * 0.04)) * capeMask * amp
              const dy = -(1.6 + 2.2 * Math.cos(wPhase)) * capeMask * amp
              ux -= dx
              uy -= dy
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
