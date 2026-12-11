import react from '@vitejs/plugin-react'
import { defineConfig } from 'vite'

// https://vite.dev/config/
export default defineConfig({
  base: './', // works from any folder on your website
  plugins: [react()],
  // own port so it doesn't clash with your other website on 5173
  server: { port: 5280, strictPort: true },
  preview: { port: 5281, strictPort: true },
})
