
#version 330 core

// gets texture coordinates
in vec2 gTexCoords;
// sends fragment color to the framebuffer
out vec4 FragColor;

uniform sampler2D texture_diffuse1;
uniform float time;   // seconds since start, set from C++ with shader.setFloat("time", ...)
uniform float glitch; // 0.0 = clean body, 1.0 = fully glitched (same value the geometry shader gets)
// this face's random color from the geometry shader: rgb = tint, a = strength (0 = untouched)
flat in vec4 gFaceTint;
// see-through-ness from the geometry shader (1 = solid, 0 = invisible), blended across the face
in float gAlpha;

float hash21(vec2 p) {
    p = fract(p * vec2(123.34, 456.21));
    p += dot(p, p + 45.32);
    return fract(p.x * p.y);
}

float valueNoise(vec2 uv) {
    vec2 i = floor(uv); 
    vec2 f = fract(uv); 
    // smoothstep interpolation
    vec2 u = f * f * (3.0 - 2.0 * f);
    

    float a = hash21(i + vec2(0.0, 0.0));
    float b = hash21(i + vec2(1.0, 0.0));
    float c = hash21(i + vec2(0.0, 1.0));
    float d = hash21(i + vec2(1.0, 1.0));
    
  
    return mix(mix(a, b, u.x), mix(c, d, u.x), u.y);
}

// fbm = several layers of valueNoise stacked (needs valueNoise defined above it)
float fbm(vec2 uv) {
    float total = 0.0;
    float amplitude = 0.5;
    float frequency = 1.0;
    
    for (int i = 0; i < 5; i++) {
        total += valueNoise(uv * frequency) * amplitude;
        // double detail
        frequency *= 2.0;  
        // half intensity
        amplitude *= 0.5;  
    }
    return total;
}



void main()
{
    vec2 uv = gTexCoords;
  
    FragColor = texture(texture_diffuse1, gTexCoords);
    // applying fbm noise to the color of the fragment 
    // mix(a, b, t) blends from a (t=0) to b (t=1):
    // glitch 0 -> multiply by 1.0 (original color), glitch 1 -> full noise
    float noise = fbm(gTexCoords * 4.0 + time * 0.2);
    FragColor.rgb *= mix(1.0, noise, glitch);

    // ---- per-face color ----
    // each face has its own random drifting color (picked in the geometry shader).
    // multiply the texture by it (* 1.5 so it tints instead of just darkening),
    // then blend by that face's strength: 0 = original texture, higher = more color
    vec3 tinted = FragColor.rgb * gFaceTint.rgb * 1.5;
    FragColor.rgb = mix(FragColor.rgb, tinted, gFaceTint.a);

    // fading faces + tail gradients
    FragColor.a = gAlpha;

}

