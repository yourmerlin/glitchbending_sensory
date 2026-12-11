import { useEffect, useState } from 'react'
// Where each hour's files are (made by tools/import_session.py into public/data/)
export function hourFiles(hour) {
  const dir = `data/hour_${String(hour).padStart(2, '0')}`
  return {
    obj: `${dir}/model.obj`,
    color: `${dir}/color.jpg`,
    alpha: `${dir}/alpha.png`,
    screenshot: `${dir}/screenshot.jpg`,
    bpm: `${dir}/bpm.json`,
  }
}

// the 12 hours' summaries (public/data/hours.json): [{ hour, start_clock: "13:06:25", avg_bpm, model, glitch }]
export function useHours() {
  const [hours, setHours] = useState([])
  useEffect(() => {
    fetch('data/hours.json')
      .then((r) => r.json())
      .then(setHours)
      .catch(() => setHours([]))
  }, [])
  return hours
}

// "13:06:25" -> "1:06 PM"
export function clock12(hms) {
  if (!hms) return ''
  const [h, m] = hms.split(':').map(Number)
  return `${h % 12 || 12}:${String(m).padStart(2, '0')} ${h < 12 ? 'AM' : 'PM'}`
}
