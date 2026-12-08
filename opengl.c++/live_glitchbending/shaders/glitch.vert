// vertex shader

// runs once for every vertex of the model
// so it knows where each point lands on the screen && pass its texture coordinate to the next stage (the geometry shader)

#version 330 core
// input
// from vertex struct in the VBO (Vertex Buffer Object)
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;    
layout (location = 2) in vec2 aTexCoords;

// output
// sends to geometry shader, which can move, drop, or add vertices
out vec2 TexCoords;
// the vertex's position in 3D relative to the camera ("view space"), before it's flattened onto the screen.
// the geometry shader uses it to fly pieces off through 3D space
out vec3 ViewPos;
// where the vertex is ON THE BODY (doesn't change when the body spins or the camera moves),
// roughly -0.5 .. 0.5 in each direction. used to make petals break off in patches
out vec3 BodyPos;


uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform vec3 modelCenter;   // middle of the body's bounding box (from the c++ code)
uniform float modelSize;    // length of the body's bounding box

void main()
{
    TexCoords = aTexCoords;
    BodyPos = (aPos - modelCenter) / modelSize;
    vec4 viewPos = view * model * vec4(aPos, 1.0);
    ViewPos = viewPos.xyz;
    gl_Position = projection * viewPos;
}
