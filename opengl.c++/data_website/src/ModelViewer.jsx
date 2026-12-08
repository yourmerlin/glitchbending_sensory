import { Suspense, useMemo } from 'react'
import { Canvas, useLoader } from '@react-three/fiber'
import { OrbitControls, useProgress } from '@react-three/drei'
import * as THREE from 'three'
import { OBJLoader } from 'three/examples/jsm/loaders/OBJLoader.js'

// The 3D space inside the model box: one hourly export from the C++ program.
//   drag = turn around it, scroll = zoom, right-drag = move
//
// files = { obj, color, alpha } (alpha is optional: only saved when something fades)
// The colors are already baked into the images, so there's no lighting:
// it looks exactly like the C++ window.
export default function ModelViewer({ files }) {
  const { active } = useProgress() // true while the files are downloading
  return (
    <div style={{ position: 'relative', width: '100%', height: '100%' }}>
      <Canvas
        camera={{ fov: 45, position: [0, 0, 2.5], near: 0.01, far: 100 }}
        gl={{ antialias: true }}
        resize={{ offsetSize: true }} // measure the box in design pixels (the page is scaled to fit the screen)
        style={{ width: '100%', height: '100%', background: 'white' }}
      >
        <Suspense fallback={null}>
          <Body files={files} />
        </Suspense>
        <OrbitControls makeDefault enableDamping target={[0, 0, 0]} minDistance={0.4} maxDistance={6} />
      </Canvas>
      {active && <div className="loading">loading…</div>}
    </div>
  )
}

function Body({ files }) {
  const object = useLoader(OBJLoader, files.obj)
  const color = useLoader(THREE.TextureLoader, files.color)
  const alpha = useLoader(THREE.TextureLoader, files.alpha ?? files.color)

  // same look as the window: unlit colors + see-through fading parts
  const body = useMemo(() => {
    color.colorSpace = THREE.SRGBColorSpace
    const material = new THREE.MeshBasicMaterial({
      map: color,
      alphaMap: files.alpha ? alpha : null,
      transparent: !!files.alpha,
      alphaTest: 0.02, // fully faded bits don't block what's behind them
      side: THREE.DoubleSide, // torn pieces are visible from both sides
    })
    const copy = object.clone()
    copy.traverse((child) => {
      if (child.isMesh) child.material = material
    })
    return copy
  }, [object, color, alpha, files.alpha])

  // the export is already centered + facing front, so it can go straight in
  return <primitive object={body} />
}
