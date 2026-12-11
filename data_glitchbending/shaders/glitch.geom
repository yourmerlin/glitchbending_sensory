

// CURRENT GEOMETRY shader logic 
// BPM will have 3 states:
// - low : < 60 bpm
// - normal : 60 - 90 bpm
// - high : > 90 bpm

// this data will be sent thru serial communication from arudino IDE 
// it will record the bpm -> it was 60 bpm -> low state (that will be communicated to the shader code)


// Thresholds: 
//[chunk_size]
//(# of lines in the file manipulated/deleted/rearranged)
// Low: 50 
// Normal: 75
// High: 125

// //[distortion_passes] (how many times it gets rearranged)
// Low: First hr = 2 passes
// Normal: First hr = 4 passes
// High: First hr = 6 passes

// //[distortion_intensity] (after the initial hour, # of passes multiplies every hour in that current state)
// Low: distortion_passes * 0.25
// Normal: distortion_passes * 0.5
// High: distortion_passes * 0.75


// geometry shader
// deleting faces
// move vertices 
// ------ LOGIC: 2 different geometry shaders -------
// ---------live updater---------
// each bpm will move the faces outward and back in a pulse
// if they are in low or normal bpm, no deletion or movement of vertices will be affected (excluding the pulse thats happening)
// this includes the fragment shader (no changes if low-normal bpm)

// only changes if high bpm is detected 
// if the bpm is high it will delete faces and move around the vertices positions
// deletion of faces will be based on the deleteAmount variable (0.0 - 1.0 = fraction of faces to delete)
// the movement of vertices will be based on the pulse variable (sin(time * beatsPerSecond * 6.2831853) * 0.5 + 0.5) and the move_dist variable (0.15)
// every second it will delete 0.05 of the faces 
// vertice location will be moved 

//---------data collection-----------

//---- glitch logic -----
// tail
// petals
// 




#version 330 core

// geometry shader
// runs once per triangle, can move, drop, or add vertices

// input is triangles (3 vertices)
layout (triangles) in;

// output is at most one triangle (3 vertices) per input triangle
layout (triangle_strip, max_vertices = 3) out;


// input texture coordinates from the vertex shader
in vec2 TexCoords[];
// 3D positions (relative to the camera) from the vertex shader, for the flying pieces
in vec3 ViewPos[];
// position on the body itself (stays the same when it spins), for breaking off in patches
in vec3 BodyPos[];
// output texture coordinates to the fragment shader
out vec2 gTexCoords;
// flat doesnt blend between corners, every pixel of the face gets the exact same value
flat out vec4 gFaceTint;
// see-through-ness per corner (1 = solid, 0 = invisible). NOT flat, so it blends across the
// face -> a tail can be solid at the body and fade out towards its tip
out float gAlpha;


uniform float time; 

uniform float bpm;        
uniform int   bpmState;  
// bpm state high_80_90
// bpm state high_90_100
// bpm state high_over_100

uniform float beatPhase; 
uniform float glitch;  

uniform float deleteAmount;
uniform float seed;       // random number picked once per run -> different face colors every run

uniform mat4  projection; // same one the vertex shader uses, to put flying pieces back on screen
uniform float modelSize;  // length of the body's bounding box (from the c++ code)

// a & b are the two edges of the triangle, from corner 1 to 0 and from corner 1 to 2
vec3 GetNormal()
{
    vec3 a = vec3(gl_in[0].gl_Position) - vec3(gl_in[1].gl_Position);
    vec3 b = vec3(gl_in[2].gl_Position) - vec3(gl_in[1].gl_Position);
    return normalize(cross(a, b));
}


// ---- wind tails ----
// how far the longest tails reach, in body-lengths.
// the first corners caught travel the full amount by 100% glitch, later ones less
const float tail_dist = 3.5;
// how many height layers the tails are split into (more = more varied heights)
const float tail_bands = 6.0;
// only a few scattered faces get pulled into tails (0.04 = 1 in 25 of all faces),
// so they read as separate strokes across the body instead of one big clump
const float tail_fraction = 0.12;
// tails can't stretch forever: each one SNAPS somewhere between these lengths (body-lengths).
// most snap short, only a few get long (like quick pen flicks with the odd long stroke)
const float tail_snap_min = 0.08;
const float tail_snap_max = 1.0;
// how much tails curve up / down (0 = dead straight horizontal lines)
const float tail_curve = 0.25;
// when a tail snaps: this fraction fades away, the rest break free and float off as petals
const float tail_delete_chance = 0.5;
// how see-through the tip of a tail is (0 = fades to nothing at the tip, 1 = solid all the way)
const float tail_tip_alpha = 0.05;
// how slowly things fade out (in glitch amount: 0.1 = about 10 - 20 seconds at normal heart rate)
const float fade_slowness = 0.1;




// ---- petals ----
// fraction of faces that break off as whole "petals" (0.75 = 3 in 4). the rest make wind tails
const float petal_fraction = 0.75;
// how far a petal flies, compared to the size of the body (1.0 = one body-length)
const float petal_dist = 2.5;
// how much petals break off in PATCHES (1.0) instead of randomly one by one (0.0)
const float petal_patchiness = 0.65;
// petals shrink away + vanish after flying this far (body-lengths), each one a bit different
const float petal_vanish_min = 1.2;
const float petal_vanish_max = 2.4;



float hash(float n)
{
    return fract(sin(n) * 43758.5453);
}

// ---- contour distortion (scanline shift) ----
// like a glitched video: every horizontal "row" of the screen slides sideways by a different amount,
// so the outline of the body goes wavy + jagged in horizontal bands
// how far the most-pushed rows slide at full glitch (body-lengths).
// the push only grows as the glitch builds, so the contour keeps creeping further left
const float scan_strength = 0.35;
// how many blocky bands down the screen (more = thinner, finer steps)
const float scan_bands = 28.0;
// how much of the shift is smooth organic curves (1.0) vs blocky steps (0.0)
const float scan_smoothness = 0.6;
// how fast the shape of the push slowly changes (small = holds its shape and keeps pushing)
const float scan_drift = 0.04;

float hash(float n);

// smooth random noise along a line (no repeating pattern, unlike sin)
float noise1(float x)
{
    float i = floor(x);
    float f = fract(x);
    float u = f * f * (3.0 - 2.0 * f);
    return mix(hash(i), hash(i + 1.0), u);
}

// several layers of noise at odd sizes stacked together -> organic, never-repeating curve
float fbm1(float x)
{
    float total = 0.0, amp = 0.5, freq = 1.0;
    for (int i = 0; i < 4; i++)
    {
        total += noise1(x * freq + float(i) * 17.31) * amp;
        freq *= 2.13;     // not exactly 2, so the layers never line up into a pattern
        amp  *= 0.5;
    }
    return total / 0.9375;   // 0 .. 1
}

// how far the row at this screen height slides to the left (0 = not at all, 1 = the most)
//   ndcY = height on screen: -1 bottom .. 1 top
float rowShift(float ndcY)
{
    // organic curve down the body. the height gets bent by another slow noise first
    // (a "domain warp"), so the bulges have uneven, natural spacing
    float t = time * scan_drift;
    float warped = ndcY * 2.3 + (noise1(ndcY * 1.7 + t * 0.7 + seed) - 0.5) * 1.2;
    float curve = fbm1(warped + t + seed * 0.37);
    curve = smoothstep(0.15, 0.85, curve);   // more contrast: some rows barely move, some push far

    // blocky bands -> jagged steps (fixed per run, so they keep pushing instead of jumping around)
    float row = floor(ndcY * scan_bands);
    float stepShift = hash(row * 7.13 + seed);
    stepShift = stepShift * stepShift * stepShift;   // mostly small, a few big jumps

    return mix(stepShift, curve, scan_smoothness);
}

// spins point p around an axis by some angle (used to tumble the flying pieces)
vec3 rotateAround(vec3 p, vec3 axis, float angle)
{
    float c = cos(angle), s = sin(angle);
    return p * c + cross(axis, p) * s + axis * dot(axis, p) * (1.0 - c);
}


void main()
{
    float id = float(gl_PrimitiveIDIn);
    float beatIndex = floor(beatPhase);

    
// delete faces based on deleteamount (0.0 - 1.0 = fraction of faces to delete)
    // each face has its own moment it starts fading. once deleteAmount passes it, the face
    // slowly fades out (instead of popping off) and stays gone
    float deleteAt = hash(id * 3.7 + 1.1);
    float faceAlpha = 1.0 - smoothstep(0.0, fade_slowness * 0.2, deleteAmount - deleteAt);
    if (faceAlpha <= 0.001)
        return;

    // ---- contour distortion ----
    // slide each corner left depending on how high it is on screen. the push only grows
    // with the glitch, so the outline keeps creeping further left.
    // everything else (tails, petals) starts from these pushed positions


    float scanAmount = scan_strength * pow(glitch, 1.3) * modelSize;
    vec3 base[3];
    float push[3];     // 0 .. 1, how pushed each corner's row is
    for (int k = 0; k < 3; k++)
    {
        float ndcY = gl_in[k].gl_Position.y / gl_in[k].gl_Position.w;
        push[k] = rowShift(ndcY);
        base[k] = ViewPos[k] - vec3(push[k] * scanAmount, 0.0, 0.0);
    }
    
    
    // "this explosion effect" based on time 
    // pushes outward

    // one full in-and-out per heartbeat (6.283 = 2*pi = one full sine wave)
    float pulse = sin(beatPhase * 6.2831853) * 0.5 + 0.5;
 
    float move_dist = 0.05;   // how far the pulse pushes out (was 0.15, made subtler)
    float magnitude = clamp(pulse * move_dist * hash(id), 0.0, move_dist);


    vec3 normal = GetNormal();

    // moves corner of the triangle 
    // 3 vertices = 1 face/triangle
    // 1 vertice pos changes but the selected vertice is random
    // 

    // each beat = "pass"
    float seed = id * 13.0 + beatIndex * 17.0;

    // pick a random corner: 0 = a, 1 = b, 2 = c
    // hash gives 0.0-0.999, *3 gives 0.0-2.999, floor turns it into 0, 1, or 2

    int pick = int(floor(hash(seed) * 3.0));

    // ---- wind ----
    // corners get picked up by the wind one by one and slowly FLOW AWAY to the left,
    // stretching their triangle into a streak until they drift off the left edge of the screen.
    // gl_Position is already in screen space here, so -x always = left of the screen
    // (no matter where the camera is)

    // these use a "stable" seed (no beatIndex) so a corner keeps flowing smoothly
    // instead of snapping to a new place every heartbeat
    float windSeed = id * 13.0;
    int windPick = int(floor(hash(windSeed) * 3.0));            // which corner catches the wind

    // each corner has its own moment it gets caught (0.0 - 1.0 of the glitch).
    // once the glitch passes that moment, the corner starts travelling and keeps going.
    float caughtAt = hash(windSeed + 4.0);
    // only a few random faces become tails (and never ones that are petals)
    bool isPetalFace = hash(id * 29.0) < petal_fraction;
    bool isTail = !isPetalFace && hash(windSeed + 8.0) < tail_fraction / (1.0 - petal_fraction);
    bool affected = isTail && glitch > caughtAt;
    float travelled = max(glitch - caughtAt, 0.0);              // how long it's been flying

    float speed = 0.5 + 0.5 * hash(windSeed + 1.0);             // some corners fly faster than others
    float sway  = hash(windSeed + 2.0) * 6.2831853;             // each corner wobbles on its own timing

    // ---- height bands ----
    // every tail belongs to one of [tail_bands] layers. each layer rises or sinks by a different
    // amount as it flows, has its own length and its own wave, so the tails spread out into
    // separate heights instead of all running in flat parallel lines
    float band = floor(hash(windSeed + 5.0) * tail_bands);      // 0, 1, 2 ... tail_bands-1
    float bandSeed = band * 3.17 + 11.0;                        // fixed, so a layer never jumps
    float bandRise = (hash(bandSeed) * 2.0 - 1.0) * tail_curve; // sinks .. rises
    float bandLen  = 0.55 + 0.45 * hash(bandSeed + 1.0);        // some layers reach further
    float bandWave = hash(bandSeed + 2.0) * 6.2831853;          // each layer ripples on its own timing

    // how far along its tail this corner is, in body-lengths.
    // starts slow, then picks up speed (like being lifted by the wind)
    // tails grow out of the END of the pushed contour: corners in rows that are pushed far
    // get long tails continuing the push left, rows that barely moved only get short flicks
    float pushScale = mix(0.15, 1.0, push[windPick]);
    float blown = pow(travelled, 1.5) * speed * bandLen * tail_dist * pushScale;

    // curve: the tail bends up or down more the further it goes (like smoke rising / sinking)
    float rise = bandRise * blown * (0.5 + 0.5 * blown)
               + (hash(windSeed + 3.0) * 2.0 - 1.0) * 0.12 * blown;   // small spread inside the layer

    // ripples travelling along the tail (the "blown" term makes the wave move down its length)
    float rippleY = sin(blown * 2.2 - time * 0.9 + bandWave + sway * 0.3) * 0.18 * tail_curve * blown;
    float rippleZ = cos(blown * 1.6 - time * 0.6 + bandWave * 1.7)        * 0.25 * blown;

    // in 3D (relative to the camera): -x = left of the screen, y = up, z = towards you
    vec3 windOffset = vec3(-blown, rise + rippleY, rippleZ) * modelSize;

    // heartbeat pulse pushes the whole triangle out -> back (triangle keeps its shape)
    vec4 pulseOffset = vec4(normal * magnitude, 0.0);

 
    // randomizer for the triangle (id + seed)
    float faceSeed = id * 7.31 + seed;

    // each face gets its own random starting point on 3 sine waves (rgb)
    // every face drifts thru colors on their own (so its unique to that face)
    // one full wave = 6.282 = 2*pi
    vec3 phase = vec3(hash(faceSeed), hash(faceSeed + 1.0), hash(faceSeed + 2.0)) * 6.2831853;
    vec3 faceColor = sin(time * 0.5 + phase) * 0.5 + 0.5;   // 0-1 per channel


    // glitch starts @ 0 -> glitch grows stronger
    float tintAmount = (hash(faceSeed + 3.0) < glitch) ? 0.6 * glitch : 0.0;

    // ---- petals ----
    // like a sculpture made of petals coming apart in the wind:
    // faces peel off the body in patches, then flutter + rock + spiral as the wind carries
    // them left, and finally shrink away once they've drifted far enough.
    // the triangle keeps its shape, it just leaves.
    float pieceSeed = id * 29.0;
    bool isPiece = hash(pieceSeed) < petal_fraction;

    // WHEN it breaks off (0.0 - 1.0 of the glitch).
    // mixes a random number with a smooth pattern across the body, so neighbouring petals
    // tend to go around the same time -> the body erodes in patches instead of evenly
    vec3 b = (BodyPos[0] + BodyPos[1] + BodyPos[2]) / 3.0;
    float patches = sin(b.x * 7.1 + 1.3) * sin(b.y * 5.3 + 0.7) * sin(b.z * 6.7 + 2.1)
                  + 0.5 * sin(b.y * 13.0 + b.x * 9.0 + 0.4);
    float patch01 = clamp(patches * 0.6 + 0.5, 0.0, 1.0);
    float breakAt = 0.03 + 0.97 * mix(hash(pieceSeed + 1.0), patch01, petal_patchiness);

    // ---- snapping tails ----
    // a tail stretches until it reaches its limit, then snaps:
    // either it disappears, or the face breaks free and floats off as a petal
    // cubing the random number makes most of them small, with only a few near the max
    float snapAt = mix(tail_snap_min, tail_snap_max, pow(hash(windSeed + 6.0), 3.0));
    bool pastSnap = !isPiece && affected && blown > snapAt;

    // how long ago (in glitch) it snapped: undo blown = pow(travelled, 1.5) * k
    float tailK = speed * bandLen * tail_dist * pushScale;
    float snapTime = pow(snapAt / tailK, 1.0 / 1.5);

    // the ones that get deleted keep stretching a little while they slowly fade away
    bool tailFading = pastSnap && hash(windSeed + 7.0) < tail_delete_chance;
    if (tailFading)
    {
        faceAlpha *= 1.0 - clamp((travelled - snapTime) / fade_slowness, 0.0, 1.0);
        if (faceAlpha <= 0.001)
            return;
    }
    // the others break free as petals
    bool tailSnapped = pastSnap && !tailFading;

    // how long it's been flying as a petal
    float flown = isPiece ? max(glitch - breakAt, 0.0)
                          : (tailSnapped ? travelled - snapTime : 0.0);
    bool flying = (isPiece && flown > 0.0) || tailSnapped;

    // a snapped tail starts its flight from where the stretched face was (its middle had moved
    // a third of the way along the tail), so it breaks off instead of springing back to the body
    vec3 snapStart = tailSnapped
        ? vec3(-snapAt, bandRise * snapAt * (0.5 + 0.5 * snapAt), 0.0) * modelSize / 3.0
        : vec3(0.0);

    // direction it's carried (relative to the camera): -x = left of the screen
    vec3 flyDir = normalize(vec3(-1.0,
                                 (hash(pieceSeed + 2.0) * 2.0 - 1.0) * 0.35,   // up / down
                                 (hash(pieceSeed + 3.0) * 2.0 - 1.0) * 0.6));  // towards / away from you
    float flySpeed = 0.5 + 0.5 * hash(pieceSeed + 4.0);
    // eases in so it starts by gently lifting off, then gets carried away
    float flyDist = pow(flown, 1.3) * flySpeed * petal_dist * modelSize;
    float along = flyDist / modelSize;          // how far it's flown, in body-lengths

    // grows from 0 -> 1 right after breaking off, so the fluttering doesn't pop in suddenly
    float freed = min(flown * 20.0, 1.0);
    float bobPhase = hash(pieceSeed + 5.0) * 6.2831853;

    // path: sinks a little at first (petals are light but not weightless), then rides the gusts,
    // spiralling gently around its path as it goes
    vec3 path = vec3(0.0,
                     -0.12 * along + sin(along * 2.0 + bobPhase) * 0.2 * along,
                     cos(along * 1.5 + bobPhase * 1.3) * 0.3 * along) * modelSize;
    vec3 spiral = vec3(0.0, sin(along * 5.0 + time * 0.8 + bobPhase), cos(along * 5.0 + time * 0.8 + bobPhase))
                * 0.06 * modelSize * freed;

    // flutter: rocks back and forth like a falling petal, while slowly turning over
    vec3 rockAxis = normalize(vec3(hash(pieceSeed + 6.0), hash(pieceSeed + 7.0), hash(pieceSeed + 8.0)) * 2.0 - 1.0);
    vec3 spinAxis = normalize(vec3(hash(pieceSeed + 9.0), hash(pieceSeed + 10.0), hash(pieceSeed + 11.0)) * 2.0 - 1.0);
    float rockAngle = sin(time * (2.0 + 2.0 * hash(pieceSeed + 12.0)) + bobPhase) * 0.9 * freed;
    float spinAngle = flown * 8.0 + time * 0.4 * freed;

    // shrinks away once it's flown far, then disappears (keeps the left side from cluttering up)
    float vanishAt = mix(petal_vanish_min, petal_vanish_max, hash(pieceSeed + 13.0));
    // fades out over the last half of its trip while shrinking a little
    float petalFade = 1.0 - smoothstep(vanishAt * 0.5, vanishAt, along);
    if (flying && petalFade <= 0.001)
        return;
    float petalScale = mix(0.5, 1.0, petalFade);
    if (flying) faceAlpha *= petalFade;

    vec3 pieceCenter = (base[0] + base[1] + base[2]) / 3.0;

    // output the 3 corners
    for (int j = 0; j < 3; j++)
    {
        gl_Position = projection * vec4(base[j], 1.0);

        if (flying)
        {
            // move the whole triangle in 3D, then put it back on the screen with the projection
            // rock + spin around the petal's own center, shrinking as it fades
            vec3 corner = (base[j] - pieceCenter) * petalScale;
            corner = rotateAround(corner, rockAxis, rockAngle);
            corner = rotateAround(corner, spinAxis, spinAngle);
            vec3 p = pieceCenter + snapStart + corner + flyDir * flyDist + path + spiral;
            gl_Position = projection * vec4(p, 1.0);
        }
        else if (affected && j == windPick)
            gl_Position = projection * vec4(base[j] + windOffset, 1.0);

        // tails: the pulled-out tip is see-through, so the stroke fades from the body outwards
        bool isTip = !flying && affected && j == windPick;
        gAlpha = faceAlpha * (isTip ? tail_tip_alpha : 1.0);

        gTexCoords = TexCoords[j];
        gFaceTint  = vec4(faceColor, tintAmount);   
        EmitVertex();       
    }
    EndPrimitive();           
}
