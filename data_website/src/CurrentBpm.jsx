import { bpmAt, clockAt } from './heartData'

// The heart rate where the line in the bpm graph is, plus the time of day.
export default function CurrentBpm({ data, time }) {
  const bpm = data ? bpmAt(data.readings, time) : null
  return (
    <div className="current-bpm">
      <div className="current-bpm-number">
        {bpm ?? '--'}
        <span className="current-bpm-unit">bpm</span>
      </div>
      <div className="current-bpm-time">{data ? clockAt(data.start_clock, time) : '--:--:--'}</div>
    </div>
  )
}
