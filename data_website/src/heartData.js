import { useEffect, useState } from 'react'

// One hour of heart rate: { hour, start_clock: "03:45:00", length_seconds: 3600, readings: [[seconds, bpm], ...] }
// (seconds = since the start of the hour)
export function useHourData(url) {
  const [data, setData] = useState(null)
  useEffect(() => {
    let cancelled = false
    fetch(url)
      .then((r) => r.json())
      .then((d) => !cancelled && setData(d))
      .catch(() => !cancelled && setData(null))
    return () => {
      cancelled = true
    }
  }, [url])
  return data
}

// readings more than this far from the line count as "no data" (watch off / gap)
const MAX_GAP = 30

// heart rate at a moment: the closest reading, or null if there's none nearby
export function bpmAt(readings, seconds) {
  if (!readings?.length) return null
  // binary search for the first reading at/after this moment
  let lo = 0
  let hi = readings.length - 1
  while (lo < hi) {
    const mid = (lo + hi) >> 1
    if (readings[mid][0] < seconds) lo = mid + 1
    else hi = mid
  }
  let best = readings[lo]
  if (lo > 0 && Math.abs(readings[lo - 1][0] - seconds) < Math.abs(best[0] - seconds)) best = readings[lo - 1]
  return Math.abs(best[0] - seconds) <= MAX_GAP ? best[1] : null
}

// "03:45:00" + 125 seconds -> "03:47:05"
export function clockAt(startClock, seconds) {
  const [h, m, s] = startClock.split(':').map(Number)
  const total = Math.floor(h * 3600 + m * 60 + s + seconds) % 86400
  const pad = (n) => String(n).padStart(2, '0')
  return `${pad(Math.floor(total / 3600))}:${pad(Math.floor(total / 60) % 60)}:${pad(total % 60)}`
}
