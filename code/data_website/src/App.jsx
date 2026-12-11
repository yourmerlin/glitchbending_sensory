import { useState } from 'react'
import Stage from './Stage'
import HomeScreen from './HomeScreen'
import InspectScreen from './InspectScreen'

// two screens: home (pick an hour) -> inspect (look at that hour) -> back
export default function App() {
  const [screen, setScreen] = useState('home')
  const [selectedHour, setSelectedHour] = useState(null) // nothing picked until you click a box

  return (
    <Stage>
      {screen === 'home' ? (
        <HomeScreen
          selectedHour={selectedHour}
          onSelectHour={setSelectedHour}
          onStart={() => setScreen('inspect')}
        />
      ) : (
        <InspectScreen
          hour={selectedHour}
          onBack={() => {
            setSelectedHour(null) // coming back = start fresh, nothing picked
            setScreen('home')
          }}
        />
      )}
    </Stage>
  )
}
