// Where everything sits, in design pixels (the screens are designed at 1080 x 1920).
// Measured from datavisualization_home.png and datavisualization_inspect_model.png.

export const DESIGN_WIDTH = 1080
export const DESIGN_HEIGHT = 1920

// ---- home screen ----
// the 12 hour boxes (left, top, width, height), measured from borders.png.
// order = hour 1 -> 12, top to bottom in each column, left column first
const BOXES_OFFSET = { x: 30, y: 522 }   // where borders.png sits on the screen
const BOX_W = 203
const BOX_H = 300
const BOX_CORNERS = [
  [10, 269], [10, 610], [7, 950],     // column 1
  [271, 186], [271, 524], [271, 864], // column 2
  [530, 88], [528, 420], [528, 767],  // column 3
  [790, 7], [789, 347], [788, 693],   // column 4
]
export const HOUR_BOXES = BOX_CORNERS.map(([x, y], i) => ({
  hour: i + 1,
  left: BOXES_OFFSET.x + x,
  top: BOXES_OFFSET.y + y,
  width: BOX_W,
  height: BOX_H,
}))

// start + back share one spot (the back button's spot in the inspect mockup, so it stays inside
// the blue grid there), so the button doesn't jump when the screen changes
export const BUTTON_SPOT = { left: 676, top: 1667, width: 337, height: 188 }
export const START_BUTTON = BUTTON_SPOT // the home mockup had it at left 712, top 1694

// ---- inspect screen ----
// "frame" = where the svg goes, "inside" = the empty white area inside its border (for content)
export const MODEL_BOX = {
  frame: { left: 183, top: 277, width: 715, height: 1272 },
  inside: { left: 189, top: 283, width: 703, height: 1260 },
}
export const CURRENT_BPM_BOX = {
  frame: { left: 81, top: 381, width: 299, height: 199 },
  inside: { left: 102, top: 402, width: 257, height: 157 },
}
export const BPM_GRAPH_BOX = {
  frame: { left: 575, top: 1358, width: 403, height: 334 },
  inside: { left: 606, top: 1389, width: 341, height: 272 },
}
export const BACK_BUTTON = BUTTON_SPOT
