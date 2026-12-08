import { place } from './Stage'

// One hour's box on the home screen, drawn like selected_x_box.svg / selected_box.svg:
// a frame with little square handles on the corners.
//  - no image yet -> blue X (the placeholder look from the design)
//  - image        -> the hour's picture fills the box (later: the hourly screenshot)
//  - hovered or selected -> pink frame + pink glow (colors are in index.css)
const BLUE = '#3FA2D6'
const HANDLE = 12.26

export default function HourBox({ box, selected, image, onSelect }) {
  const { width: w, height: h } = box
  const corners = [[0, 0], [w, 0], [w, h], [0, h]]

  return (
    <button
      className={'hour-box' + (selected ? ' selected' : '')}
      style={place(box)}
      onClick={onSelect}
      aria-label={`hour ${box.hour}`}
      aria-pressed={selected}
    >
      {image && <img className="hour-image" src={image} alt="" />}
      <svg width={w} height={h} viewBox={`0 0 ${w} ${h}`} className="hour-frame">
        {!image && <rect x="1.5" y="1.5" width={w - 3} height={h - 3} fill="white" />}
        {!image && (
          <>
            <line x1="0" y1={h} x2={w} y2="0" stroke={BLUE} strokeWidth="3" />
            <line x1={w} y1={h} x2="0" y2="0" stroke={BLUE} strokeWidth="3" />
          </>
        )}
        <rect x="1.5" y="1.5" width={w - 3} height={h - 3} fill="none" stroke="currentColor" strokeWidth="3" />
        {corners.map(([x, y], i) => (
          <rect
            key={i}
            x={x - HANDLE / 2}
            y={y - HANDLE / 2}
            width={HANDLE}
            height={HANDLE}
            fill="white"
            stroke="currentColor"
            strokeWidth="2"
          />
        ))}
      </svg>
      {/* which hour of the 12 */}
      <span className="hour-label">{box.hour}</span>
    </button>
  )
}
