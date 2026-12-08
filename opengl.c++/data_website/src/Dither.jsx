import { useEffect, useRef } from 'react'
import { DESIGN_WIDTH, DESIGN_HEIGHT } from './layout'

// A pixel dither on top of the background (ordered / Bayer dither, like old computer graphics):
// the bluer the background underneath, the denser the blue pixels. it fades out where the
// background turns pale yellow / white. Made from the background image itself, so it follows it.
const CELL = 4                          // size of each dither pixel (design px)
const DOT = [63, 162, 214]              // #3FA2D6  button blue
const STRENGTH = 0.55                   // how solid each dither pixel is (0 - 1)
const BLUE_FULL = 36                    // how blue (blue - red) the background has to be for the densest pattern
// 4x4 Bayer matrix: the order pixels switch on in, so patterns grow evenly
const BAYER = [0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5]

export default function Dither({ src }) {
  const canvasRef = useRef(null)

  useEffect(() => {
    const w = DESIGN_WIDTH / CELL
    const h = DESIGN_HEIGHT / CELL
    const image = new Image()
    image.onload = () => {
      // shrink the background to one pixel per dither cell
      const sample = document.createElement('canvas')
      sample.width = w
      sample.height = h
      const sctx = sample.getContext('2d')
      sctx.imageSmoothingEnabled = false // sample (not blend), so thin grid lines don't smear into the gradient
      sctx.drawImage(image, 0, 0, w, h)
      const bg = sctx.getImageData(0, 0, w, h).data

      const canvas = canvasRef.current
      if (!canvas) return
      canvas.width = w
      canvas.height = h
      const ctx = canvas.getContext('2d')
      const out = ctx.createImageData(w, h)
      for (let y = 0; y < h; y++) {
        for (let x = 0; x < w; x++) {
          const i = (y * w + x) * 4
          // grid lines + solid shapes (dark) are left alone: only the soft gradient gets dithered
          if (bg[i] < 150) continue
          const blueness = Math.min(1, Math.max(0, (bg[i + 2] - bg[i]) / BLUE_FULL))
          const threshold = (BAYER[(y % 4) * 4 + (x % 4)] + 0.5) / 16
          if (blueness * 0.85 > threshold) {
            out.data[i] = DOT[0]
            out.data[i + 1] = DOT[1]
            out.data[i + 2] = DOT[2]
            out.data[i + 3] = Math.round(STRENGTH * 255)
          }
        }
      }
      ctx.putImageData(out, 0, 0)
    }
    image.src = src
  }, [src])

  return <canvas ref={canvasRef} className="dither" aria-hidden="true" />
}
