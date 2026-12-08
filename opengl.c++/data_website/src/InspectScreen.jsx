import { useState } from 'react'
import { place } from './Stage'
import ModelViewer from './ModelViewer'
import BpmGraph from './BpmGraph'
import CurrentBpm from './CurrentBpm'
import { useHourData } from './heartData'
import { MODEL_BOX, CURRENT_BPM_BOX, BPM_GRAPH_BOX, BACK_BUTTON } from './layout'

// Inspect: one hour up close.
//  - model box   -> the 3D model you can turn around
//  - bpm graph   -> the hour's heart rate; drag the line to move through the hour
//  - current bpm -> the heart rate + time of day where the line is
// The "slot" divs are the empty white insides of each frame.

// placeholder: hour 1 of the real pulsoid replay (public/placeholder). later: the picked hour's files
const PLACEHOLDER_MODEL = {
  obj: 'placeholder/hour_01_model.obj',
  color: 'placeholder/hour_01_model_color.jpg',
  alpha: 'placeholder/hour_01_model_alpha.png',
}
const PLACEHOLDER_BPM = 'placeholder/hour_01_bpm.json'

export default function InspectScreen({ hour, onBack }) {
  const data = useHourData(PLACEHOLDER_BPM)
  const [time, setTime] = useState(0) // seconds into the hour, where the line is

  return (
    <div className="screen">
      <img className="screen-bg" src="screens/inspect/background_grids.png" alt="" />

      <img style={place(MODEL_BOX.frame)} src="screens/inspect/model_box_area.svg" alt="" />
      <div className="slot" style={place(MODEL_BOX.inside)} data-hour={hour}>
        <ModelViewer files={PLACEHOLDER_MODEL} />
      </div>

      <img style={place(CURRENT_BPM_BOX.frame)} src="screens/inspect/current_bpm.svg" alt="" />
      <div className="slot" style={place(CURRENT_BPM_BOX.inside)}>
        <CurrentBpm data={data} time={time} />
      </div>

      <img style={place(BPM_GRAPH_BOX.frame)} src="screens/inspect/bpm_graph.svg" alt="" />
      <div className="slot" style={place(BPM_GRAPH_BOX.inside)}>
        <BpmGraph data={data} time={time} onTimeChange={setTime} />
      </div>

      <button className="image-button" style={place(BACK_BUTTON)} onClick={onBack} aria-label="back to home">
        <img src="screens/inspect/back_button.png" alt="" />
      </button>
    </div>
  )
}
