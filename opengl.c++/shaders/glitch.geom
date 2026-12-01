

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

#version 330 core

// geometry shader
// runs once per triangle, can move, drop, or add vertices

// input is triangles (3 vertices)
layout (triangles) in;

// output is at most one triangle (3 vertices) per input triangle
layout (triangle_strip, max_vertices = 3) out;


// input texture coordinates from the vertex shader
in vec2 TexCoords[];
// output texture coordinates to the fragment shader
out vec2 gTexCoords;


uniform float time;  

uniform float starting_bpm;
uniform float low_bpm;
uniform float normal_bpm;
uniform float high_bpm; 
       
uniform float deleteAmount;  

// a & b are the two edges of the triangle, from corner 1 to 0 and from corner 1 to 2
vec3 GetNormal()
{
    vec3 a = vec3(gl_in[0].gl_Position) - vec3(gl_in[1].gl_Position);
    vec3 b = vec3(gl_in[2].gl_Position) - vec3(gl_in[1].gl_Position);
    return normalize(cross(a, b));
}


float hash(float n)
{
    return fract(sin(n) * 43758.5453);
}


void main()
{
    float id = float(gl_PrimitiveIDIn);


    float beatsPerSecond = high_bpm / 60.0; // convert bpm to beats per second
    float beatIndex = floor(time * beatsPerSecond);

    
// delete faces based on deleteamount (0.0 - 1.0 = fraction of faces to delete)
    if (hash(id + beatIndex * 17.0) < deleteAmount)
        return;

    
    // "this explosion effect" based on time 
    // pushes outward

    float pulse = sin(time * beatsPerSecond * 6.2831853) * 0.5 + 0.5;
 
    float move_dist = 0.15;
    float magnitude = clamp(pulse * move_dist * hash(id), 0.0, move_dist);

    vec3 normal = GetNormal();

    // output from the 3 corners of the triangle, pushed outward along the normal vector
    for (int i = 0; i < 3; i++)
    {
        gl_Position = gl_in[i].gl_Position + vec4(normal * magnitude, 0.0);
        gTexCoords  = TexCoords[i];
        EmitVertex();          // send this corner on
    }
    EndPrimitive();            // the 3 corners form one finished triangle
}
