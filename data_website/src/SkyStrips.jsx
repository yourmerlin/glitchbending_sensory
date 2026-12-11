import { place } from './Stage'
import { DESIGN_HEIGHT } from './layout'

// The 3 sky pictures from the home background (bg_nochange.png):
//  - each strip drifts up out of the top of the screen and comes back in from the bottom (loops),
//    starting from where it is in the design, staying in its own column
//  - inside each strip, the sky also scrolls on its own loop (the picture + an upside-down copy,
//    so the loop has no seam)
// The look of the movement is in index.css (search "sky").
const RISE_SPEED = 45 // how fast the strips drift up (design px per second)

const SKIES = [
  { image: 'blueskyboxes 1.png', left: 712, top: 132, width: 207, height: 560, seconds: 38, up: true },   // top right
  { image: 'blueskyboxes4 2.png', left: 122, top: 444, width: 236, height: 813, seconds: 52, up: false }, // left
  { image: 'blueskyboxes2 1.png', left: 511, top: 960, width: 114, height: 870, seconds: 44, up: true },  // bottom middle
]

export default function SkyStrips() {
  return SKIES.map((sky, i) => {
    const loop = sky.height * 2 // one picture + its flipped copy
    // rise: from just below the screen to just above it, started part way so it begins where it's designed
    const below = DESIGN_HEIGHT - sky.top
    const above = -(sky.top + sky.height)
    const riseTime = (below - above) / RISE_SPEED
    const rise = {
      '--rise-from': `${below}px`,
      '--rise-to': `${above}px`,
      '--rise-time': `${riseTime}s`,
      animationDelay: `${-(below / (below - above)) * riseTime}s`,
    }
    return (
      <div key={i} className="sky" style={{ ...place(sky), ...rise }} aria-hidden="true">
        <div
          className={sky.up ? 'sky-scroll sky-up' : 'sky-scroll sky-down'}
          style={{ '--loop': `${-loop}px`, '--sky-time': `${sky.seconds}s` }}
        >
          {/* picture, flipped, picture, flipped: scrolling by one pair loops seamlessly */}
          {[false, true, false, true].map((flipped, k) => (
            <img
              key={k}
              src={`screens/home/${sky.image}`}
              alt=""
              className={flipped ? 'sky-image sky-flipped' : 'sky-image'}
              style={{ width: sky.width, height: sky.height }}
            />
          ))}
        </div>
      </div>
    )
  })
}
