import { useEffect, useState } from 'react'
import { DESIGN_WIDTH, DESIGN_HEIGHT } from './layout'

// Keeps the 1080 x 1920 design whole on any screen: scales it to fit and centers it.
// Everything inside is positioned in design pixels, so it matches the mockups exactly.
export default function Stage({ children }) {
  const [scale, setScale] = useState(1)

  useEffect(() => {
    const fit = () =>
      setScale(Math.min(window.innerWidth / DESIGN_WIDTH, window.innerHeight / DESIGN_HEIGHT))
    fit()
    window.addEventListener('resize', fit)
    return () => window.removeEventListener('resize', fit)
  }, [])

  return (
    <div className="viewport">
      <div
        className="stage"
        style={{
          width: DESIGN_WIDTH,
          height: DESIGN_HEIGHT,
          transform: `translate(-50%, -50%) scale(${scale})`,
        }}
      >
        {children}
      </div>
    </div>
  )
}

// shorthand for "put this at left/top/width/height"
export const place = (r) => ({ position: 'absolute', left: r.left, top: r.top, width: r.width, height: r.height })
