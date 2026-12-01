// vertex shader

// runs once for every vertex of the model
// so it knows where each point lands on the screen && pass its texture coordinate to the next stage (the geometry shader)

#version 330 core
// input
from vertex struct in the VBO (Vertex Buffer Object)
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;    
layout (location = 2) in vec2 aTexCoords;

// output
// sends to geometry shader, which can move, drop, or add vertices
out vec2 TexCoords;


uniform mat4 model;        
uniform mat4 view;      
uniform mat4 projection; 

void main()
{
    TexCoords = aTexCoords;
    gl_Position = projection * view * model * vec4(aPos, 1.0);
}
