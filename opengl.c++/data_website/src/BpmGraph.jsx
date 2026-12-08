import { useEffect, useRef } from 'react'

// The hour's heart rate as a mirrored waveform (like the reference: stacked bars
// spreading out from a center line), in the design's colors on white.
// Left = start of the hour, right = end. Taller + deeper blue = higher bpm, empty = no data.
// Drag (or click) to move the line through time.

const COLUMNS = 120          // 30 seconds per column
const ROW = 7                // height of each stacked bar (design px)
const LOW_BPM = 60           // bpm that makes the smallest wave
const HIGH_BPM = 140         // bpm that fills the box

// the design's palette, light -> deep as the heart rate goes up (same ranges as the 3 models)
const PALE_SKY = [189, 230, 250]    // #BDE6FA  backgrounds
const BUTTON_CYAN = [114, 209, 249] // #72D1F9  start / back button
const BUTTON_BLUE = [63, 162, 214]  // #3FA2D6  button arrow + X lines
const GRID_BLUE = [48, 90, 217]     // #305AD9  frames + grids
function colorFor(bpm) {
  if (bpm >= 100) return GRID_BLUE  // 100+
  if (bpm >= 90) return BUTTON_BLUE // 90 - 100
  if (bpm >= 80) return BUTTON_CYAN // 80 - 90
  return PALE_SKY                   // calm
}
const rgba = ([r, g, b], a) => `rgba(${r}, ${g}, ${b}, ${a})`

// repeatable "random" 0..1 (same picture every time it's drawn)
function noise(n) {
  const s = Math.sin(n) * 43758.5453
  return s - Math.floor(s)
}

export default function BpmGraph({ data, time, onTimeChange }) {
  const canvasRef = useRef(null)
  const dragging = useRef(false)

  // draw the waveform (only when the data changes)
  useEffect(() => {
    const canvas = canvasRef.current
    const w = canvas.clientWidth
    const h = canvas.clientHeight
    const dpr = 2
    canvas.width = w * dpr
    canvas.height = h * dpr
    const ctx = canvas.getContext('2d')
    ctx.scale(dpr, dpr)
    ctx.fillStyle = 'white'
    ctx.fillRect(0, 0, w, h)
    if (!data) return

    const length = data.length_seconds
    const mid = h / 2
    const colW = w / COLUMNS
    const rowsMax = Math.floor(mid / ROW)

    // faint center line through the whole hour
    ctx.fillStyle = rgba(GRID_BLUE, 0.25)
    ctx.fillRect(0, mid - 1, w, 2)

    // group readings into columns
    const cols = Array.from({ length: COLUMNS }, () => [])
    for (const [t, bpm] of data.readings) {
      const c = Math.min(COLUMNS - 1, Math.floor((t / length) * COLUMNS))
      cols[c].push(bpm)
    }

    cols.forEach((list, c) => {
      if (!list.length) return
      const avg = list.reduce((a, b) => a + b, 0) / list.length
      const peak = Math.max(...list)
      const x = c * colW
      const barW = colW - 1
      const strength = Math.min(1, Math.max(0.08, (avg - LOW_BPM) / (HIGH_BPM - LOW_BPM)))
      const rows = Math.max(1, Math.round(strength * rowsMax))
      const color = colorFor(avg)

      // stacked bars, mirrored above + below the center:
      // strongest at the core, fading out towards the tips
      for (let i = 0; i < rows; i++) {
        const f = i / rows                                     // 0 = center, 1 = tip
        const jitter = 0.8 + 0.2 * noise(c * 13.1 + i * 7.7)   // uneven like the reference
        ctx.fillStyle = rgba(color, (0.9 - f * 0.75) * jitter)
        ctx.fillRect(x, mid - (i + 1) * ROW, barW, ROW - 1) // above
        ctx.fillRect(x, mid + i * ROW + 1, barW, ROW - 1)   // below
      }

      // thin streaks for each reading (the fine vertical lines in the reference),
      // in that reading's own color, deep blue at the column's peak
      list.forEach((bpm, k) => {
        const reach = Math.min(1, Math.max(0.05, (bpm - LOW_BPM) / (HIGH_BPM - LOW_BPM))) * rows * ROW * 0.9
        const sx = x + ((k + 0.5) / list.length) * barW
        ctx.fillStyle = bpm === peak ? rgba(GRID_BLUE, 0.9) : rgba(colorFor(bpm), 0.6)
        ctx.fillRect(sx, mid - reach, 0.8, reach * 2)
      })

      // soft glowing core on the center line
      ctx.save()
      ctx.shadowColor = rgba(color, 0.9)
      ctx.shadowBlur = 6
      ctx.fillStyle = rgba(GRID_BLUE, 1)
      ctx.fillRect(x, mid - 1.5, barW, 3)
      ctx.restore()
    })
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
