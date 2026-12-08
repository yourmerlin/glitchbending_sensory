import { useRef, useState } from 'react'
import HourBox from './HourBox'
import Arrows from './Arrows'
import Title from './Title'
import SkyStrips from './SkyStrips'
import Dither from './Dither'
import { place } from './Stage'
import { hourFiles } from './hourFiles'
import { HOUR_BOXES, START_BUTTON } from './layout'

// Home: background, the typing title, the moving cursor arrows, the 12 hour boxes and start.
// Pick an hour, press start -> inspect screen for that hour.
// Start with nothing picked -> the boxes flash pink as a hint to pick one first.
export default function HomeScreen({ selectedHour, onSelectHour, onStart }) {
  const [hint, setHint] = useState(0) // changes each time, so the flash replays
  const arrowsRef = useRef(null)

  const pressStart = () => {
    if (selectedHour) onStart()
    else setHint((n) => n + 1)
  }

  // mouse position over the screen (-1 .. 1 from the middle) -> the arrows lean towards it
  const followMouse = (e) => {
    const rect = e.currentTarget.getBoundingClientRect()
    const mx = ((e.clientX - rect.left) / rect.width) * 2 - 1
    const my = ((e.clientY - rect.top) / rect.height) * 2 - 1
    arrowsRef.current?.style.setProperty('--mx', mx.toFixed(3))
    arrowsRef.current?.style.setProperty('--my', my.toFixed(3))
  }

  return (
    <div className="screen" onPointerMove={followMouse}>
      <img className="screen-bg" src="screens/home/bg_nochange.png" alt="" />
      <Dither src="screens/home/bg_nochange.png" />
      <SkyStrips />
      <Title />

      <div key={hint} className={'hour-boxes' + (hint ? ' hint' : '') + (selectedHour ? ' has-selection' : '')}>
        {HOUR_BOXES.map((box) => (
          <HourBox
            key={box.hour}
            box={box}
            selected={box.hour === selectedHour}
            image={hourFiles(box.hour).screenshot}
            onSelect={() => onSelectHour(box.hour)}
          />
        ))}
      </div>

      {/* in front of the boxes like the mockup (clicks pass through to the boxes) */}
      <Arrows ref={arrowsRef} />

      <button className="image-button" style={place(START_BUTTON)} onClick={pressStart} aria-label="start">
        <img src="screens/home/start_button.png" alt="" />
      </button>
    </div>
  )
}
