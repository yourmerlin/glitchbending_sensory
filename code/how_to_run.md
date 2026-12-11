  1. Live version
  cd "C:\Users\susan\OneDrive\Desktop\fall 2026\glitchbending_sensory\glitchbending_sensory\opengl.c++\live_glitchbending"
  .\run.bat
  You can also just double-click run.bat in that folder. Leave the command window that opens next to it running.

  2. Website
  cd "C:\Users\susan\OneDrive\Desktop\fall 2026\glitchbending_sensory\glitchbending_sensory\opengl.c++\data_website"
  npm run build
  npm run preview
  Leave this window open; closing it stops the website. You only need npm run build again after you change something.

  3. Open the website fullscreen (in a third window, after the preview is running)
  & "C:\Program Files\Google\Chrome\Application\chrome.exe" --kiosk --user-data-dir="$env:TEMP\glitch-kiosk" http://localhost:5281
  --user-data-dir makes kiosk mode work even if Chrome is already open. To exit kiosk mode, press Alt+F4.