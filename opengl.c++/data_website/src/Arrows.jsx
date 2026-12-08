import { forwardRef, useEffect, useState } from 'react'
import { place } from './Stage'
import { ARROWS, ARROWS_SVG } from './arrowShapes'

// The 12 pixel cursor arrows from arrow_clusters.svg, moving along their trail:
//  1. trail  - they appear one at a time (fading + sliding in), from the start of the
//              trail (bottom left) to its end (the small ones, top left). when the whole trail is
//              there it holds, fades out together, and starts again
//  2. float  - a slow drift + slight tilt, every arrow on its own timing
//  3. mouse  - leans towards your mouse; bigger arrows move more, so they feel closer
// The look of each step is in index.css (search "arrows").

// order along the trail (numbers = arrows in arrowShapes.js, sorted top to bottom)
const TRAIL_ORDER = [11, 10, 9, 7, 8, 6, 5, 3, 1, 0, 2, 4]

const STEP_MS = 450   // time between one arrow appearing and the next
const HOLD_MS = 3500  // how long the full trail stays before fading out
const FADE_MS = 900   // fade out (keep in sync with .arrows-fading in index.css)
const PAUSE_MS = 700  // empty pause before it starts again

const biggest = Math.max(...ARROWS.map((a) => a.size))
const stillPlease = () => window.matchMedia('(prefers-reduced-motion: reduce)').matches

const Arrows = forwardRef(function Arrows(_, ref) {
  const [shown, setShown] = useState(() => (stillPlease() ? ARROWS.length : 0)) // how far along the trail
  const [fading, setFading] = useState(false)

  useEffect(() => {
    if (stillPlease()) return // motion turned off in the system settings -> just show the whole trail
    let timer
    const next = (count) => {
      if (count < ARROWS.length) {
        setShown(count + 1)
        timer = setTimeout(() => next(count + 1), STEP_MS)
      } else {
        timer = setTimeout(() => {
          setFading(true)
          timer = setTimeout(() => {
            setFading(false)
            setShown(0)
            timer = setTimeout(() => next(0), PAUSE_MS)
          }, FADE_MS)
        }, HOLD_MS)
      }
    }
    timer = setTimeout(() => next(0), PAUSE_MS)
    return () => clearTimeout(timer)
  }, [])

  return (
    <svg
      ref={ref}
      className={'arrows' + (fading ? ' arrows-fading' : '')}
      style={place(ARROWS_SVG)}
      viewBox={`0 0 ${ARROWS_SVG.width} ${ARROWS_SVG.height}`}
      aria-hidden="true"
    >
      {ARROWS.map((arrow, i) => {
        const visible = TRAIL_ORDER.indexOf(i) < shown
        // repeatable per-arrow differences (so they never float in sync)
        const r = (n) => {
          const s = Math.sin((i + 1) * 12.9898 + n * 78.233) * 43758.5453
          return s - Math.floor(s)
        }
        const vars = {
          '--depth': (arrow.size / biggest).toFixed(2),
          '--float-time': `${(5 + r(1) * 4).toFixed(2)}s`,
          '--float-delay': `${(-r(2) * 9).toFixed(2)}s`,
          '--float-x': `${((r(3) - 0.5) * 16).toFixed(1)}px`,
          '--float-y': `${((r(4) - 0.5) * 16).toFixed(1)}px`,
          '--tilt': `${((r(5) - 0.5) * 8).toFixed(1)}deg`,
          // where it slides in from (a few px away)
          '--jump-x': `${((r(8) - 0.5) * 12).toFixed(1)}px`,
          '--jump-y': `${((r(9) - 0.5) * 12).toFixed(1)}px`,
        }
        return (
          <g key={i} className="arrow-mouse" style={vars}>
            <g className="arrow-float">
              <g className={visible ? 'arrow-trail shown' : 'arrow-trail'}>
                <path d={arrow.fill} fill="white" />
                {arrow.squares.map((d, k) => (
                  <path key={k} d={d} fill="#000600" />
                ))}
              </g>
            </g>
          </g>
        )
      })}
    </svg>
  )
})

export default Arrows
