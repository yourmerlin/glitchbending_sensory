import { useEffect, useRef } from 'react'

// The hour's heart rate, drawn like a grainy heatmap (ref: a8332c5c...jpg):
//  - top strip: a thin line of the bpm with faint dotted guides
//  - below: pixelated speckle in bands that line up with the line above: wherever the line peaks,
//    the speckle underneath gets denser (darker); dips get sparse. no data = a faint dot pattern
// Representative, not exact: the shading is stretched between THIS hour's own calm + intense moments
// and snapped to a few steps (like the gray levels in the ref), so the patterns show.
// Left = start of the hour, right = end. Drag (or click) to move the line through time.

const STEPS = 120           // 30 second slices of the hour (shared by the line + the speckle)
const LEVELS = 5            // shading steps, white -> solid
const GRAIN = 3             // size of each speckle pixel (design px) - bigger = more pixelated
const LINE_STRIP = 0.24     // share of the height used by the line graph on top
const GRID_BLUE = [48, 90, 217] // #305AD9  frames + grids
const rgba = ([r, g, b], a) => `rgba(${r}, ${g}, ${b}, ${a})`

// repeatable random numbers (the grain looks the same every time)
function makeRandom(seed) {
  let x = seed >>> 0 || 1
  return () => {
    x ^= x << 13
    x ^= x >>> 17
    x ^= x << 5
    return (x >>> 0) / 4294967296
  }
}

export default function BpmGraph({ data, time, onTimeChange }) {
  const canvasRef = useRef(null)
  const dragging = useRef(false)

  // draw (only when the data changes)
  useEffect(() => {
    const canvas = canvasRef.current
    const w = canvas.clientWidth
    const h = canvas.clientHeight
    const dpr = 2
    const W = Math.round(w * dpr)
    const H = Math.round(h * dpr)
    canvas.width = W
    canvas.height = H
    const ctx = canvas.getContext('2d')
    ctx.fillStyle = 'white'
    ctx.fillRect(0, 0, W, H)
    if (!data) return

    const length = data.length_seconds
    const random = makeRandom(data.hour * 7919)
    // this hour's calm + intense ends (ignoring the odd spike), so its own ups and downs show
    const sorted = data.readings.map(([, bpm]) => bpm).sort((a, b) => a - b)
    const low = sorted[Math.floor(sorted.length * 0.05)] ?? 60
    const high = Math.max(low + 5, sorted[Math.floor(sorted.length * 0.95)] ?? 140)
    const lineH = Math.round(H * LINE_STRIP)
    const gridTop = lineH + 6 * dpr
    const gridH = H - gridTop

    // ---- the hour's average bpm every 30 seconds (null = no data) ----
    const bins = Array.from({ length: STEPS }, () => [0, 0])
    for (const [t, bpm] of data.readings) {
      const k = Math.min(STEPS - 1, Math.floor((t / length) * STEPS))
      bins[k][0] += bpm
      bins[k][1]++
    }
    const avgAt = bins.map(([sum, n]) => (n ? sum / n : null))

    // speckle on a coarse pixel grid: each GRAIN x GRAIN square is on or off,
    // and the blocks' edges follow that grid too (stepped, like pixels)
    const G = GRAIN * dpr
    const densityAt = (k) => {
      if (avgAt[k] === null) return -1
      const f = Math.min(1, Math.max(0, (avgAt[k] - low) / (high - low)))
      return Math.max(0.06, Math.round(f * (LEVELS - 1)) / (LEVELS - 1))
    }
    for (let gy = 0; gy * G < gridH; gy++) {
      for (let gx = 0; gx * G < W; gx++) {
        // same moment in time as the line straight above this pixel
        const density = densityAt(Math.min(STEPS - 1, Math.floor(((gx + 0.5) * G / W) * STEPS)))
        const roll = random()
        if (density < 0) {
          // no data: a faint dot every other pixel
          if (gx % 2 === 0 && gy % 2 === 0) {
            ctx.fillStyle = rgba(GRID_BLUE, 0.25)
            ctx.fillRect(gx * G + G / 3, gridTop + gy * G + G / 3, G / 3, G / 3)
          }
          continue
        }
        if (roll < density) {
          ctx.fillStyle = rgba(GRID_BLUE, 1)
          ctx.fillRect(gx * G, gridTop + gy * G, G, G)
        }
      }
    }

    // ---- line graph strip on top ----
    // the line uses the hour's full range (lowest -> highest), so every peak + dip shows
    const lineLow = sorted[0] ?? low
    const lineHigh = Math.max(lineLow + 5, sorted[sorted.length - 1] ?? high)
    const yFor = (bpm) => lineH - 4 * dpr - ((bpm - lineLow) / (lineHigh - lineLow)) * (lineH - 8 * dpr)
    // dotted guides: calm end, middle, intense end of this hour
    ctx.fillStyle = rgba(GRID_BLUE, 0.35)
    for (const g of [lineLow, (lineLow + lineHigh) / 2, lineHigh]) {
      const y = Math.round(yFor(g))
      for (let x = 0; x < W; x += 5 * dpr) ctx.fillRect(x, y, dpr, dpr)
    }
    // the bpm line, averaged every 30 seconds (breaks where there's no data)
    ctx.strokeStyle = rgba(GRID_BLUE, 0.9)
    ctx.lineWidth = 1.5 * dpr
    ctx.lineJoin = 'miter' // sharp peaks + dips
    ctx.lineCap = 'butt'
    ctx.beginPath()
    let drawing = false
    for (let k = 0; k < STEPS; k++) {
      if (avgAt[k] === null) {
        drawing = false
        continue
      }
      const x = ((k + 0.5) / STEPS) * W
      if (drawing) ctx.lineTo(x, yFor(avgAt[k]))
      else ctx.moveTo(x, yFor(avgAt[k]))
      drawing = true
    }
    ctx.stroke()
  }, [data])

  // pointer position -> seconds into the hour
  const moveTo = (e) => {
    if (!data) return
    const rect = canvasRef.current.getBoundingClientRect() // already scaled with the page
    const f = Math.min(1, Math.max(0, (e.clientX - rect.left) / rect.width))
    onTimeChange(f * data.length_seconds)
  }

  const linePos = data ? (time / data.length_seconds) * 100 : 0

  return (
    <div
      className="bpm-graph"
      onPointerDown={(e) => {
        dragging.current = true
        e.currentTarget.setPointerCapture(e.pointerId)
        moveTo(e)
      }}
      onPointerMove={(e) => dragging.current && moveTo(e)}
      onPointerUp={() => (dragging.current = false)}
      onPointerCancel={() => (dragging.current = false)}
    >
      <canvas ref={canvasRef} />
      <div className="playhead" style={{ left: `${linePos}%` }}>
        <span className="playhead-handle" />
      </div>
    </div>
  )
}
