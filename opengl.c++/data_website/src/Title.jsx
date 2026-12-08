import { useEffect, useState } from 'react'
import { place } from './Stage'
import { TITLE } from './arrowShapes'
import { line1Text, line2Text, rightHandleLine, rightHandleDot, leftHandleLine, leftHandleDot } from './titleShapes'

// The title, typed out like code in an editor (drawn from title.svg):
//  1. "{then i() }" types in letter by letter behind a blinking cursor
//  2. the cursor drops to the next line and types "<br />"
//  3. it holds for a moment, deletes backwards letter by letter (like backspace), and types again (loops forever)
// The boxes, the blue highlight + selection handles always stay; only the text types.

// where the cursor stops after each typed character (x in title.svg), measured from the letters
const LINE1_STOPS = [792, 841, 914, 992, 1062, 1100, 1134, 1178, 1218, 1255, 1310] // { t h e n _ i ( ) _ }
const LINE2_STOPS = [1098, 1180, 1230, 1258, 1312, 1390]                         // < b r _ / >
const LINE1_START = 740
const LINE2_START = 1020

const TYPE_MS = 130       // time per character (a little random on top, so it feels typed by hand)
const START_DELAY = 600   // pause before typing starts
const LINE_PAUSE = 500    // pause before the second line
const HOLD_MS = 2500      // how long the finished title stays before it deletes
const DELETE_MS = 60      // time per deleted character (faster + steadier than typing, like holding backspace)

const stillPlease = () => window.matchMedia('(prefers-reduced-motion: reduce)').matches
const ALL = LINE1_STOPS.length + LINE2_STOPS.length

export default function Title() {
  // how many characters are typed so far (line 1 first, then line 2)
  const [typed, setTyped] = useState(() => (stillPlease() ? ALL : 0))

  useEffect(() => {
    if (stillPlease()) return
    let timer
    const typeNext = (n) => {
      if (n >= ALL) {
        // finished: hold, then delete backwards
        timer = setTimeout(() => deleteNext(ALL), HOLD_MS)
        return
      }
      const wait = TYPE_MS * (0.6 + Math.random() * 0.8) + (n === LINE1_STOPS.length ? LINE_PAUSE : 0)
      timer = setTimeout(() => {
        setTyped(n + 1)
        typeNext(n + 1)
      }, wait)
    }
    const deleteNext = (n) => {
      if (n <= 0) {
        // all gone: pause, then type it all again
        timer = setTimeout(() => typeNext(0), START_DELAY)
        return
      }
      timer = setTimeout(() => {
        setTyped(n - 1)
        deleteNext(n - 1)
      }, DELETE_MS)
    }
    timer = setTimeout(() => typeNext(0), START_DELAY)
    return () => clearTimeout(timer)
  }, [])

  const line1Done = Math.min(typed, LINE1_STOPS.length)
  const line2Done = Math.max(0, typed - LINE1_STOPS.length)
  const onLine2 = typed >= LINE1_STOPS.length
  const line1Edge = line1Done ? LINE1_STOPS[line1Done - 1] : LINE1_START
  const line2Edge = line2Done ? LINE2_STOPS[line2Done - 1] : LINE2_START
  const handle = { fill: 'white', strokeWidth: 0.75, stroke: 'black' }

  return (
    <svg className="title no-pointer" style={place(TITLE)} viewBox="0 0 1922 1080" role="img" aria-label="{then i() } <br />">
      <defs>
        <clipPath id="typed-line1">
          <rect x="700" y="230" width={line1Edge - 700} height="140" />
        </clipPath>
        <clipPath id="typed-line2">
          <rect x="977" y="393" width={line2Edge - 977} height="134" />
        </clipPath>
      </defs>

      {/* line 1: the text box (already there) + the typed text */}
      <rect x="717.5" y="230.5" width="618" height="133" fill="white" stroke="black" />
      {[[1328.38, 353.375], [709.375, 222.375], [1018.38, 222.375], [1018.38, 356.375], [709.375, 353.375], [1328.38, 222.375]].map(([x, y]) => (
        <rect key={`${x}-${y}`} x={x} y={y} width="14.25" height="14.25" {...handle} />
      ))}
      <path d={line1Text} fill="black" clipPath="url(#typed-line1)" />

      {/* line 2: the blue highlight + selection handles (always there) + the typed text */}
      <rect x="977" y="393" width="453" height="134" fill="white" />
      <g>
        <rect x="977" y="393" width="453" height="134" fill="#B1CEFA" fillOpacity="0.5" />
        <path d={rightHandleLine} fill="#305AD9" />
        <path d={rightHandleDot} fill="#305AD9" />
        <path d={leftHandleLine} fill="#305AD9" />
        <path d={leftHandleDot} fill="#305AD9" />
      </g>
      <path d={line2Text} fill="black" clipPath="url(#typed-line2)" />

      {/* the blinking typing cursor */}
      {onLine2 ? (
        <rect className="title-cursor" x={line2Edge + 4} y="408" width="5" height="104" fill="black" />
      ) : (
        <rect className="title-cursor" x={line1Edge + 4} y="246" width="5" height="104" fill="black" />
      )}
    </svg>
  )
}
