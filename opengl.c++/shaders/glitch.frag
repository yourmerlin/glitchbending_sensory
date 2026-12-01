
#version 330 core

// gets texture coordinates
in vec2 gTexCoords;
// sends fragment color to the framebuffer
out vec4 FragColor;

uniform sampler2D texture_diffuse1;
uniform float time;   // seconds since start, set from C++ with shader.setFloat("time", ...)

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
    FragColor.rgb *= fbm(gTexCoords * 4.0 + time * 0.2); 

}

