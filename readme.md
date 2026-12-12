# then i {<br/>}

an interactive installation and data visualization about stress and burnout. my live heart rate destroys a 3D scan of my body apart in real time. the higher my pulse, the more i come undone ~ glitching, fracturing, breaking down like corrupted data. this is how burnout feels: constantly overwhelmed, barely holding together, betting i'll make it one more time.

## how it works

I wear an Apple Watch that measures my heart rate and sends it to Pulsoid. Pulsoid does two things: it streams my BPM in real time, and it keeps a history I can export later as a .csv. So the project can react to me live and also look back over a longer 
stretch of time.

### live input visualization

You pick a character (a 3D body scan) and the program connects to Pulsoid to read my heart rate as it happens. While my BPM is above 90, the body keeps glitching more and more, going from clean to fully broken in about 4 minutes of a high heart rate. When my heart rate drops back to 90 or below, the glitching stops but doesn't undo itself. The damage stays until it's reset.

### data visualization

#### visually

Each model is 1 hour of my heart rate data, and a session is 12 hours. Every hour has 2 "passes" through the glitch-bending pipeline, one every 30 minutes. At each pass, the program checks my average BPM since the last pass. If it's over 80 BPM, the body glitches a little more (+2.5%). If it's 80 or below, nothing changes for that pass. The glitch never heals during a session, so the damage piles up hour after hour.

At the end of each hour, that hour's average BPM decides which version of my body gets used:

- under 100 BPM → model 1 (normal)
- 100–110 BPM → model 2
- 110+ BPM → model 3

#### computationally

Pulsoid streams the heart rate data and stores it, and I export it as a .csv file. That file is what the data visualization is built on, since it gives me accurate, long-term data. The C++ program replays the .csv and runs through the whole day in a few seconds. It splits the data into hour time slots, averages the BPM for each pass and each hour, and runs the glitch-bending pipeline based on those averages. At the end of every hour it saves the glitched body as a 3D model (.obj) plus a screenshot. It also writes spreadsheets of the hours, the passes and the BPM for every minute. A Python script then copies each hour's model and BPM into the website, where you can click into any hour to see the glitched model and its heart rate graph.

## how i made it

- Researching how OBJ file formats work
- Learning about computer graphics

I did research on how OBJ file formats work since they are the most readable 3d file formats. Because they are listed in rows, which is represented in positions on a coordinate system. My first though was writing it in java through processing because of existing 3D and geometry libraries. I felt like I lacked control and could not re-render in live time at a consistent fast speed. I was editing the OBJ file every time, which wasn't actually controling the specific vertices/faces, only the string in the text file

This led to self-learning c++, dive deeper into computer graphics and memory management. Re-rendering these large models takes alot of computation
