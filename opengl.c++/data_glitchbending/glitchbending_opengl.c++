
// ------ OUR LOGIC FLOW -------

// load 3D model
// class of model
// sub-class (attribute) of vertices, indices, textures
// processNode -> processMesh -> loadMaterialTextures
// use framebuffers to help with optimization
// struct vertex textures should be a global variable so it can run in the GPU


// struct vertex, indicies, textures (because c++ is a compiled language, we need to define the struct before we can use it in the Mesh class)
// use geometry shader effet to create the explosion(be able to move vertices in the coordinate system

// you can use time to have a dynamic/live effect
// heart rate (BPM) comes from a watch through the Pulsoid app (see PulsoidWatch)
// bpm -> send to shader (global var for bpm)


// would need to pull my obj file 


// get the normal vector of the triangle (3 vertices) and use it to move the vertices in the direction of the normal vector

// include file + libraries 
#include <glad/glad.h>
#include <GLFW/glfw3.h>


#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

#include <assimp/Importer.hpp>
#include <assimp/scene.h>   
#include <assimp/postprocess.h>

#include "shaders/shader.h"


#include <vector>
#include <string>
#include <iostream>
#include <cstddef>
#include <random>
#include <fstream>
#include <filesystem>
#include <chrono>
#include <algorithm>
#include <memory>
#include <ctime>
#include <sstream>
#include <map>

// for saving screenshots as .jpg
#define STBI_MSC_SECURE_CRT
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <stb_image_write.h>
using namespace std;

// window 
// 16:9 so the 1920x1080 menu design fits without cutting off the edges
const unsigned int SCR_WIDTH = 1280;
const unsigned int SCR_HEIGHT = 720;



// ----- data structs -------

// my logic is having them as seperate struc so i can have a better control of the attributes of the model (vertices, indices, textures) and be able to manipulate them in the shader
struct Vertex {
    glm::vec3 Position;
    glm::vec3 Normal;
    glm::vec2 TexCoords;
};


// struct to hold the texture data (id, type, path)
struct Texture {
    unsigned int id;
    string type;
    string path;
};


// texture upload
unsigned int TextureFromFile(const char *path, const string &directory)
{
    string filename = directory + '/' + string(path);

    unsigned int textureID;
    glGenTextures(1, &textureID);

    int width, height, nrComponents;
    unsigned char *data = stbi_load(filename.c_str(), &width, &height, &nrComponents,0);

    if (data)
    {
        // how pixels are laid out
        GLenum format = GL_RGB;
        if (nrComponents == 1) format = GL_RED;
        else if (nrComponents == 4) format = GL_RGBA;

        glBindTexture(GL_TEXTURE_2D, textureID);

        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);

        glGenerateMipmap(GL_TEXTURE_2D);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    }
    else{
        cout << "Texture failed to load D:" << filename << endl;
    }

    stbi_image_free(data);
    return textureID;
}



// ------ mesh class ------

// 1 drawable model that is stored in the GPU
// so i dont need to send the data to the gpu every frame since its already stored there

class Mesh {
    public:
        vector<Vertex> vertices;
        vector<unsigned int> indices;
        vector<Texture> textures;

        Mesh(vector<Vertex> vertices, vector<unsigned int> indices, vector<Texture> textures)
        {
            this->vertices = vertices;
            this->indices = indices;
            this->textures = textures;

            setupMesh();
        }
// calling shader program to draw mesh (shader program is alr compiled and linked in the shader class)
        void Draw(Shader &shader)
        {
            

            // a shader reads textures from numbered slots (you can have multiple textures in one shader)
            // setint tells the shader which slot to read from 
            // puts the texture in that slot (glbindtexture) is like how the name sounds, it is binding the texture to that specific slot

            unsigned int diffuseNr = 1;
            unsigned int specularNr = 1;
            for (unsigned int i = 0; i < textures.size(); i++)
            {
                glActiveTexture(GL_TEXTURE0 + i);

                string number;

                if (textures[i].type == "texture_diffuse")
                    number = to_string(diffuseNr++);    
                else
                    number = to_string(specularNr++);

                shader.setInt(textures[i].type + number, i);
                glBindTexture(GL_TEXTURE_2D, textures[i].id);
            }

            // bingding the vertex array (points to the vertex buffer and index buffer) 
            // because it remembers it from the setup mesh fun (so it knows what to draw and how to draw it)
            glBindVertexArray(VAO);

            // because it takes 3 indicies to make a triangle
            // it just draws the triangle based on the order of the vertices in the index buffer (the order of the vertices in the index buffer is important)


            // vertex shader -> geometry shader -> fragment shader.
            glDrawElements(GL_TRIANGLES, (GLsizei)indices.size(), GL_UNSIGNED_INT, 0);
            glBindVertexArray(0);

            // reset to slot 0 so later code starts from a known state
            glActiveTexture(GL_TEXTURE0);
        }
private:
    unsigned int VAO, VBO, EBO;

    void setupMesh()
    {
        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &VBO);
        glGenBuffers(1, &EBO);

        glBindVertexArray(VAO);

        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(), GL_STATIC_DRAW);

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);

        // location 0
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0);

        // location 1 
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, Normal));

        // location 2
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, TexCoords));
        
        glBindVertexArray(0);

    }
};

class Model {
    public:
        glm::vec3 minBound = glm::vec3( 1e9f);
        glm::vec3 maxBound = glm::vec3 ( -1e9f);

        unsigned int vertexCount = 0, triangleCount = 0;
        string sourcePath;   // the .obj file this was loaded from (used when exporting)

        Model(const string &path)
        {
            sourcePath = path;
            loadModel(path);
        }

        // full path of the model's main image texture ("" if it has none)
        string firstTextureFile() const
        {
            return textures_loaded.empty() ? "" : directory + "/" + textures_loaded[0].path;
        }

        size_t textureCount() const {
            return textures_loaded.size();
        }

        // used by the export, which captures + colors the model one piece (mesh) at a time
        size_t meshTotal() const { return meshes.size(); }
        void DrawMesh(size_t i, Shader &shader) { meshes[i].Draw(shader); }
        // the image a piece is painted with (0 = none)
        unsigned int meshTexture(size_t i) const
        {
            for (const Texture& t : meshes[i].textures)
                if (t.type == "texture_diffuse") return t.id;
            return 0;
        }


        // ---------- draw  shader-------
        void Draw(Shader &shader)
        {
            for (unsigned int i = 0; i < meshes.size(); i++)
                meshes[i].Draw(shader);
        }
    private:
        vector<Mesh> meshes;
        string directory;
        vector<Texture> textures_loaded;

        // using assip to load the model and process it into meshes & textures
        // assimp is a library that converts a variety of 3D model formats into a common format for the code to read 

        void loadModel(const string &path)
        {
            Assimp::Importer importer;
            // reads file -> convert to scene object 
            // (contains meshes, materials, texture etc..)
            const aiScene *scene = importer.ReadFile(path,
                aiProcess_Triangulate | aiProcess_FlipUVs | aiProcess_GenSmoothNormals
            );

            // check if wrong path/broke file & gives null scene 
            if (!scene || (scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE) || !scene->mRootNode)
            {
                cout << "ERROR::ASSIMP::" << importer.GetErrorString() << endl;
                return;
            }

            directory = path.substr(0, path.find_last_of('/'));

            processNode(scene->mRootNode, scene);
        }
void processNode(aiNode *node, const aiScene *scene)
{
    // process meshes in a node then recursively process its children
    // instead of processing the whole scene at once, we can process the node 
    // which contains the mesh (v, vn, vt) && any children nodes 
    // we have better control of the model & can manipulate the model in the shader
    // and can specifically call it 

    for (unsigned int i = 0; i < node->mNumMeshes; i++)
    {
        aiMesh *mesh = scene->mMeshes[node->mMeshes[i]];
        meshes.push_back(processMesh(mesh, scene));
    }
    for (unsigned int i = 0; i < node->mNumChildren; i++)
    {
        processNode(node->mChildren[i], scene);
    }
}

Mesh processMesh(aiMesh *mesh, const aiScene *scene)
{

    vector<Vertex> vertices;
    vector<unsigned int> indices;
    vector<Texture> textures;

    for (unsigned int i = 0; i < mesh->mNumVertices;i++)
    {
        Vertex vertex;

        vertex.Position = glm::vec3(mesh->mVertices[i].x,
                                    mesh->mVertices[i].y,
                                    mesh->mVertices[i].z
        );

        if (mesh->HasNormals())
            vertex.Normal = glm::vec3(mesh->mNormals[i].x,
                                      mesh->mNormals[i].y,
                                      mesh->mNormals[i].z
        );
        else 
            vertex.Normal = glm::vec3(0.0f);

        if (mesh->mTextureCoords[0])
            vertex.TexCoords = glm::vec2(mesh->mTextureCoords[0][i].x,
                                         mesh->mTextureCoords[0][i].y
            );
        else 
            vertex.TexCoords = glm::vec2(0.0f);

        minBound = glm::min(minBound, vertex.Position);
        maxBound = glm::max(maxBound, vertex.Position);

        vertices.push_back(vertex);
    }

    // indices
    for (unsigned int i = 0; i < mesh->mNumFaces;i++)
    {
        aiFace face = mesh->mFaces[i];
        for (unsigned int j = 0; j < face.mNumIndices; j++)
            indices.push_back(face.mIndices[j]);
    }
    // textures
    aiMaterial *material = scene->mMaterials[mesh->mMaterialIndex];
    
    vector<Texture> diffuseMaps = loadMaterialTextures(material, aiTextureType_DIFFUSE, "texture_diffuse");
    textures.insert(textures.end(), diffuseMaps.begin(), diffuseMaps.end());

    vector<Texture> specularMaps = loadMaterialTextures(material, aiTextureType_SPECULAR, "texture_specular");
    textures.insert(textures.end(), specularMaps.begin(), specularMaps.end());

    vertexCount += mesh->mNumVertices;
    triangleCount += mesh-> mNumFaces;

    return Mesh(vertices, indices, textures);
}
    vector<Texture> loadMaterialTextures(aiMaterial *mat, aiTextureType type, string typeName)
    {
        vector<Texture> textures;
        for(unsigned int i = 0; i < mat->GetTextureCount(type);i++)
        {
            aiString str;
            mat->GetTexture(type, i, &str);
            // check if the texture was alr loaded 
            // helps with optimization so i dont reload the same texture multiple times
            // faster to check if the texture was alr loaded than to load it again 
            bool skip = false;
            for(unsigned int j = 0; j < textures_loaded.size(); j++)
            {
                if (textures_loaded[j].path == str.C_Str())
                {
                    textures.push_back(textures_loaded[j]);
                    skip = true;
                    break;
                }
            }
            if (!skip)
            {
                Texture texture;
                texture.id = TextureFromFile(str.C_Str(), directory);
                texture.type = typeName;
                texture.path = str.C_Str();
                textures.push_back(texture);
                textures_loaded.push_back(texture);
            }
        }
        return textures;
    }
};

// -------- loading windows ------

void framebuffer_size_callback(GLFWwindow * window, int width, int height)
{
    glViewport(0,0,width, height);
}

// -------- mouse camera ------
// the camera "orbits" around the body like it's on the surface of a ball:
//   yaw   = how far around (left / right) in radians
//   pitch = how far up / down in radians
//   zoom  = how far away (1.0 = default distance, smaller = closer)
//   pan   = slides the point the camera looks at (sideways / up / down)
float camYaw = 0.0f;
float camPitch = 0.0f;
float camZoom = 1.0f;
glm::vec3 camPan = glm::vec3(0.0f);

// scroll wheel = zoom. each notch moves 10% closer / further
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset)
{
    camZoom *= (yoffset > 0) ? 0.9f : 1.1f;
    camZoom = glm::clamp(camZoom, 0.05f, 5.0f);
}

// true only on the frame a key goes down (so holding the key doesn't repeat it)
bool keyPressed(GLFWwindow* window, int key)
{
    static bool wasDown[GLFW_KEY_LAST + 1] = {};
    bool down = glfwGetKey(window, key) == GLFW_PRESS;
    bool pressed = down && !wasDown[key];
    wasDown[key] = down;
    return pressed;
}

// -------- saving screenshots + 3D models ------
// everything gets saved into the "captures" folder (next to this file)
const string CAPTURE_DIR = "captures";
// date + time down to the millisecond, so every file gets a unique name
// e.g. 20261201_143005_123
string timestamp()
{
    auto now = chrono::system_clock::now();
    time_t t = chrono::system_clock::to_time_t(now);
    int ms = (int)(chrono::duration_cast<chrono::milliseconds>(now.time_since_epoch()).count() % 1000);
    tm local;
    localtime_s(&local, &t);
    char buf[32];
    strftime(buf, sizeof(buf), "%Y%m%d_%H%M%S", &local);
    char out[40];
    snprintf(out, sizeof(out), "%s_%03d", buf, ms);
    return out;
}

// S = save what's on screen as a .jpg
// must be called AFTER drawing but BEFORE glfwSwapBuffers (that's when the frame is finished but not shown yet)
// path = where to save it ("" = captures/screenshot_<time>.jpg)
void saveScreenshot(int w, int h, string path = "")
{
    filesystem::create_directories(CAPTURE_DIR);
    if (path.empty()) path = CAPTURE_DIR + "/screenshot_" + timestamp() + ".jpg";

    vector<unsigned char> pixels((size_t)w * h * 3);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);     // rows are packed tightly (no padding)
    glReadBuffer(GL_BACK);                   // the frame we just drew
    glReadPixels(0, 0, w, h, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());

    // opengl reads bottom -> top, image files go top -> bottom, so flip it
    stbi_flip_vertically_on_write(1);
    if (stbi_write_jpg(path.c_str(), w, h, 3, pixels.data(), 95))
        cout << "Saved screenshot: " << path << endl;
    else
        cout << "Screenshot failed :(" << endl;
}

// D = save the glitched body as a 3D model (.obj + .mtl + its own colored texture)
//
// the glitch (moving corners, deleting faces, colors) only happens inside the shaders on the gpu,
// so the original model on the cpu never changes. to get the glitched version:
//
// 1. SHAPE: "transform feedback" = the gpu runs the shaders like normal, but instead of drawing
//    to the screen it writes every triangle the geometry shader outputs into a buffer we read back.
//    (positions come out in screen space, so we multiply by the inverse camera to get 3D back)
//
// 2. COLORS: the tints, noise + see-through tails are made by glitch.frag while drawing, so they
//    aren't in the shape. so we "bake" them: every triangle gets its own little spot in a new image
//    (two triangles per square, like a sheet of stickers), and glitch.frag paints each spot exactly
//    like it paints it in the window. the .obj then points each triangle at its spot.
//    -> <name>_color.jpg (the colors) + <name>_alpha.png (see-through-ness, only if anything fades)
//
// the model is saved the way it stands in the window: centered + facing front (+z), so every hour lines up.
// viewProjection = projection * view of the camera it was drawn with
// time / glitch = the same values the window used, so the colors match exactly
// dir / baseName = where + what to call the files ("" = captures/glitched_<model>_<time>)

// how big the baked color image is (pixels per side). bigger = sharper but bigger files.
// 4096 = about 4-8 MB per hour for a ~20k triangle body
const int BAKE_TEXTURE_SIZE = 4096;
// empty pixels kept around each triangle's spot so neighbours don't bleed into each other
const float BAKE_MARGIN = 2.5f;

// places triangles flat into the image. uses glitch.frag itself for the coloring
// (same names it expects from the geometry shader), so it always matches the window
const char* BAKE_VERT_SRC = R"(
#version 330 core
layout (location = 0) in vec2 aSpot;       // where in the image (0..1)
layout (location = 1) in vec2 aTexCoords;  // where on the original texture
layout (location = 2) in vec4 aFaceTint;
layout (location = 3) in float aAlpha;
out vec2 gTexCoords;
flat out vec4 gFaceTint;
out float gAlpha;
void main()
{
    gTexCoords = aTexCoords;
    gFaceTint = aFaceTint;
    gAlpha = aAlpha;
    gl_Position = vec4(aSpot * 2.0 - 1.0, 0.0, 1.0);
}
)";

unsigned int bakeProgram()
{
    static unsigned int program = 0;
    if (program) return program;

    ifstream file("shaders/glitch.frag");
    stringstream text;
    text << file.rdbuf();
    string fragSrc = text.str();

    auto compile = [](GLenum type, const char* src) {
        unsigned int s = glCreateShader(type);
        glShaderSource(s, 1, &src, NULL);
        glCompileShader(s);
        int ok;
        glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
        if (!ok) { char log[1024]; glGetShaderInfoLog(s, 1024, NULL, log); cout << "Bake shader error: " << log << endl; }
        return s;
    };
    unsigned int v = compile(GL_VERTEX_SHADER, BAKE_VERT_SRC);
    unsigned int f = compile(GL_FRAGMENT_SHADER, fragSrc.c_str());
    program = glCreateProgram();
    glAttachShader(program, v);
    glAttachShader(program, f);
    glLinkProgram(program);
    int ok;
    glGetProgramiv(program, GL_LINK_STATUS, &ok);
    if (!ok) { char log[1024]; glGetProgramInfoLog(program, 1024, NULL, log); cout << "Bake link error: " << log << endl; }
    glDeleteShader(v);
    glDeleteShader(f);
    return program;
}

void exportGlitchedOBJ(Model& body, Shader& shader, unsigned int feedbackBuffer, const glm::mat4& viewProjection,
                       float time, float glitch, const string& dir = CAPTURE_DIR, const string& baseName = "")
{
    // ---- 1. run the shaders and capture what the geometry shader outputs (one piece at a time) ----
    // each corner = gl_Position (4) + gTexCoords (2) + gFaceTint (4) + gAlpha (1)
    const int F = 11;
    vector<float> data;               // every captured corner
    vector<unsigned int> triTexture;  // which image each triangle was painted with

    shader.use();
    glEnable(GL_RASTERIZER_DISCARD);   // don't actually draw anything to the screen
    unsigned int query;                // counts how many triangles came out (some got deleted)
    glGenQueries(1, &query);
    for (size_t m = 0; m < body.meshTotal(); m++)
    {
        glBindBufferBase(GL_TRANSFORM_FEEDBACK_BUFFER, 0, feedbackBuffer);
        glBeginQuery(GL_TRANSFORM_FEEDBACK_PRIMITIVES_WRITTEN, query);
        glBeginTransformFeedback(GL_TRIANGLES);
        body.DrawMesh(m, shader);
        glEndTransformFeedback();
        glEndQuery(GL_TRANSFORM_FEEDBACK_PRIMITIVES_WRITTEN);

        unsigned int tris = 0;
        glGetQueryObjectuiv(query, GL_QUERY_RESULT, &tris);
        size_t start = data.size();
        data.resize(start + (size_t)tris * 3 * F);
        glGetBufferSubData(GL_TRANSFORM_FEEDBACK_BUFFER, 0, (size_t)tris * 3 * F * sizeof(float), data.data() + start);
        triTexture.insert(triTexture.end(), tris, body.meshTexture(m));
    }
    glDeleteQueries(1, &query);
    glBindBufferBase(GL_TRANSFORM_FEEDBACK_BUFFER, 0, 0);
    glDisable(GL_RASTERIZER_DISCARD);

    // keep only triangles you can actually see (fully faded ones are gone in the window too)
    vector<size_t> keep;
    bool fades = false;   // does anything see-through remain? (then we also save an alpha image)
    for (size_t t = 0; t < triTexture.size(); t++)
    {
        float a0 = data[(t * 3 + 0) * F + 10], a1 = data[(t * 3 + 1) * F + 10], a2 = data[(t * 3 + 2) * F + 10];
        if (glm::max(a0, glm::max(a1, a2)) < 0.004f) continue;
        if (glm::min(a0, glm::min(a1, a2)) < 0.98f) fades = true;
        keep.push_back(t);
    }

    // ---- 2. lay every triangle out in the new image + bake the colors ----
    int maxSize = 0, maxRender = 0;
    glGetIntegerv(GL_MAX_TEXTURE_SIZE, &maxSize);
    glGetIntegerv(GL_MAX_RENDERBUFFER_SIZE, &maxRender);
    const int size = glm::min(BAKE_TEXTURE_SIZE, glm::min(maxSize, maxRender));

    size_t squares = (keep.size() + 1) / 2;
    int perRow = glm::max(1, (int)ceil(sqrt((double)squares)));
    float cell = (float)size / perRow;   // pixels per square
    if (cell < 10.0f)
        cout << "Note: " << keep.size() << " triangles is a lot for a " << size
             << " image, colors will be blurry (raise BAKE_TEXTURE_SIZE)" << endl;

    // each triangle is drawn as a full half-square, but the .obj only uses a slightly
    // shrunken copy inside it (the margin). the colors are stretched outward to match,
    // so the shrunken copy gets exactly the right colors and the edges have spare pixels
    const float r2 = sqrtf(2.0f);
    const float wRight = r2 / (2.0f + r2), wOther = 1.0f / (2.0f + r2); // center point of the triangle
    float inRadius = cell * (2.0f - r2) * 0.5f;
    float shrink = glm::max((inRadius - BAKE_MARGIN) / inRadius, 0.2f);

    vector<glm::vec2> objUV(keep.size() * 3);
    map<unsigned int, vector<float>> bakeVerts;   // per image: spot(2) uv(2) tint(4) alpha(1)
    for (size_t k = 0; k < keep.size(); k++)
    {
        size_t t = keep[k];
        size_t sq = k / 2;
        float x0 = (float)(sq % perRow) * cell, y0 = (float)(sq / perRow) * cell;
        glm::vec2 P[3];
        if (k % 2 == 0) { P[0] = {x0, y0};               P[1] = {x0 + cell, y0};   P[2] = {x0, y0 + cell}; }
        else            { P[0] = {x0 + cell, y0 + cell}; P[1] = {x0, y0 + cell};   P[2] = {x0 + cell, y0}; }
        // corner 0 is always the square corner
        glm::vec2 I = P[0] * wRight + (P[1] + P[2]) * wOther;

        const float* c[3] = { &data[(t * 3 + 0) * F], &data[(t * 3 + 1) * F], &data[(t * 3 + 2) * F] };
        glm::vec2 uvI = glm::vec2(c[0][4], c[0][5]) * wRight + (glm::vec2(c[1][4], c[1][5]) + glm::vec2(c[2][4], c[2][5])) * wOther;
        float aI = c[0][10] * wRight + (c[1][10] + c[2][10]) * wOther;

        vector<float>& out = bakeVerts[triTexture[t]];
        for (int j = 0; j < 3; j++)
        {
            objUV[k * 3 + j] = (I + (P[j] - I) * shrink) / (float)size;
            glm::vec2 uv = uvI + (glm::vec2(c[j][4], c[j][5]) - uvI) / shrink;
            float a = aI + (c[j][10] - aI) / shrink;
            float v[9] = { P[j].x / size, P[j].y / size, uv.x, uv.y, c[0][6], c[0][7], c[0][8], c[0][9], a };
            out.insert(out.end(), v, v + 9);
        }
    }

    // draw into an image instead of the window
    GLint oldViewport[4];
    glGetIntegerv(GL_VIEWPORT, oldViewport);
    GLboolean hadBlend = glIsEnabled(GL_BLEND), hadDepth = glIsEnabled(GL_DEPTH_TEST), hadCull = glIsEnabled(GL_CULL_FACE);
    GLfloat oldClear[4];
    glGetFloatv(GL_COLOR_CLEAR_VALUE, oldClear);

    unsigned int fbo, target;
    glGenTextures(1, &target);
    glBindTexture(GL_TEXTURE_2D, target);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, size, size, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
    glGenFramebuffers(1, &fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, target, 0);
    glViewport(0, 0, size, size);
    glDisable(GL_BLEND);        // store the colors + see-through-ness as they are
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glClearColor(1.0f, 1.0f, 1.0f, 0.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    unsigned int program = bakeProgram();
    glUseProgram(program);
    glUniform1f(glGetUniformLocation(program, "time"), time);
    glUniform1f(glGetUniformLocation(program, "glitch"), glitch);
    glUniform1i(glGetUniformLocation(program, "texture_diffuse1"), 0);

    unsigned int vao, vbo;
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    const GLsizei stride = 9 * sizeof(float);
    glEnableVertexAttribArray(0); glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, stride, (void*)0);
    glEnableVertexAttribArray(1); glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, stride, (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(2); glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, stride, (void*)(4 * sizeof(float)));
    glEnableVertexAttribArray(3); glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, stride, (void*)(8 * sizeof(float)));
    glActiveTexture(GL_TEXTURE0);
    for (auto& [texture, verts] : bakeVerts)
    {
        glBindTexture(GL_TEXTURE_2D, texture);
        glBufferData(GL_ARRAY_BUFFER, verts.size() * sizeof(float), verts.data(), GL_STREAM_DRAW);
        glDrawArrays(GL_TRIANGLES, 0, (GLsizei)(verts.size() / 9));
    }

    vector<unsigned char> pixels((size_t)size * size * 4);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, size, size, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());

    // put everything back the way the window drawing expects it
    glBindVertexArray(0);
    glDeleteBuffers(1, &vbo);
    glDeleteVertexArrays(1, &vao);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glDeleteFramebuffers(1, &fbo);
    glDeleteTextures(1, &target);
    glViewport(oldViewport[0], oldViewport[1], oldViewport[2], oldViewport[3]);
    glClearColor(oldClear[0], oldClear[1], oldClear[2], oldClear[3]);
    if (hadBlend) glEnable(GL_BLEND);
    if (hadDepth) glEnable(GL_DEPTH_TEST);
    if (hadCull) glEnable(GL_CULL_FACE);
    shader.use();

    // ---- 3. write the files ----
    filesystem::create_directories(dir);
    string name = !baseName.empty() ? baseName
                : "glitched_" + filesystem::path(body.sourcePath).stem().string() + "_" + timestamp();
    string colorFile = name + "_color.jpg", alphaFile = name + "_alpha.png";

    // images: opengl reads bottom -> top, image files go top -> bottom, so flip it
    stbi_flip_vertically_on_write(1);
    vector<unsigned char> rgb((size_t)size * size * 3), alpha((size_t)size * size);
    for (size_t i = 0; i < (size_t)size * size; i++)
    {
        rgb[i * 3 + 0] = pixels[i * 4 + 0];
        rgb[i * 3 + 1] = pixels[i * 4 + 1];
        rgb[i * 3 + 2] = pixels[i * 4 + 2];
        alpha[i] = pixels[i * 4 + 3];
    }
    stbi_write_jpg((dir + "/" + colorFile).c_str(), size, size, 3, rgb.data(), 95);
    if (fades) stbi_write_png((dir + "/" + alphaFile).c_str(), size, size, 1, alpha.data(), size);

    // .mtl = material file, tells 3D programs which images to wrap on the model
    // (illum 0 = no lighting, the colors show exactly as baked, like in the window)
    ofstream mtl(dir + "/" + name + ".mtl");
    mtl << "newmtl main\nKa 1.0 1.0 1.0\nKd 1.0 1.0 1.0\nKs 0.0 0.0 0.0\nd 1.0\nillum 0\n"
        << "map_Kd " << colorFile << "\n";
    if (fades) mtl << "map_d " << alphaFile << "\n";
    mtl.close();

    ofstream obj(dir + "/" + name + ".obj");
    obj << "# glitchbending export, " << keep.size() << " triangles, glitch " << (int)lround(glitch * 100) << "%\n";
    obj << "mtllib " << name << ".mtl\nusemtl main\n";

    // doubles for the inverse so tiny precision errors don't wobble the points
    glm::dmat4 toWorld = glm::inverse(glm::dmat4(viewProjection));
    for (size_t k = 0; k < keep.size(); k++)
        for (int j = 0; j < 3; j++)
        {
            const float* v = &data[(keep[k] * 3 + j) * F];
            glm::dvec4 p = toWorld * glm::dvec4(v[0], v[1], v[2], v[3]);
            p /= p.w;
            obj << "v " << p.x << " " << p.y << " " << p.z << "\n";
            obj << "vt " << objUV[k * 3 + j].x << " " << objUV[k * 3 + j].y << "\n";
        }
    // every triangle has its own 3 corners (they got pulled apart by the glitch)
    // obj files count from 1, not 0
    for (size_t k = 0; k < keep.size(); k++)
    {
        size_t a = k * 3 + 1, b = a + 1, c = a + 2;
        obj << "f " << a << "/" << a << " " << b << "/" << b << " " << c << "/" << c << "\n";
    }
    obj.close();

    cout << "Saved 3D model: " << dir << "/" << name << ".obj (" << keep.size() << " triangles, "
         << size << "px colors" << (fades ? " + see-through" : "") << ")" << endl;
}

// -------- windows headers (for the internet connection below) ------
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>


// -------- heart rate from a watch (Pulsoid) ------
// the watch sends its heart rate to Pulsoid's servers (over the internet), and this
// keeps a live connection (a "websocket") open to them. every time a new reading arrives
// pulsoid sends a small message like:  {"type":"heart_rate", ..., "heartRate":{"bpm":85}}
// it all runs on a separate thread, so waiting on the internet never pauses the animation.
// the token (the "password" for reading your heart rate) lives in pulsoid_token.txt
#include <winhttp.h>
#include <thread>
#include <atomic>
#pragma comment(lib, "winhttp.lib")   // windows' built-in internet library

const string PULSOID_TOKEN_FILE = "pulsoid_token.txt";

class PulsoidWatch
{
public:
    // what the connection is doing (shown in the console)
    enum Status { Off, Connecting, Connected, BadToken };

    // call once at the start. does nothing if there's no token in the file
    void start()
    {
        string token = readToken();
        if (token.empty())
        {
            cout << "Pulsoid: no token in " << PULSOID_TOKEN_FILE << " - watch heart rate is off" << endl;
            return;
        }
        // shared with the background thread. shared_ptr = stays alive even after this object is gone
        state = make_shared<Shared>();
        auto s = state;
        // detach = runs on its own; it just ends when the program closes
        thread([s, token]() { run(s, token); }).detach();
    }

    // true if a reading arrived recently (the watch stops sending when it loses your pulse)
    bool fresh() const
    {
        if (!state || state->status != Connected) return false;
        double age = secondsNow() - state->lastReading.load();
        return age < 6.0;
    }
    float bpm() const { return state ? state->bpm.load() : 0.0f; }
    Status status() const { return state ? (Status)state->status.load() : Off; }

private:
    struct Shared
    {
        atomic<float>  bpm{ 0.0f };
        atomic<double> lastReading{ -1000.0 };   // when the last bpm came in (seconds)
        atomic<int>    status{ Connecting };
    };
    shared_ptr<Shared> state;

    static double secondsNow()
    {
        return chrono::duration<double>(chrono::steady_clock::now().time_since_epoch()).count();
    }

    // first line in the file that isn't empty / a # comment / the placeholder
    static string readToken()
    {
        ifstream file(PULSOID_TOKEN_FILE);
        string line;
        while (getline(file, line))
        {
            // trim spaces / tabs / \r off both ends
            size_t a = line.find_first_not_of(" \t\r\n\"");
            size_t b = line.find_last_not_of(" \t\r\n\"");
            if (a == string::npos) continue;
            line = line.substr(a, b - a + 1);
            if (line[0] == '#' || line == "PASTE_TOKEN_HERE") continue;
            return line;
        }
        return "";
    }

    // pulls the number after "bpm": out of a message (returns -1 if there isn't one)
    static float parseBpm(const string& msg)
    {
        size_t key = msg.find("\"bpm\"");
        if (key == string::npos) return -1.0f;
        size_t colon = msg.find(':', key);
        if (colon == string::npos) return -1.0f;
        return (float)atof(msg.c_str() + colon + 1);
    }

    // the background thread: connect, read messages, reconnect if it drops
    static void run(shared_ptr<Shared> s, string token)
    {
        float retryWait = 2.0f;   // seconds; doubles after each failure (up to 30) so it doesn't spam
        bool saidConnected = false;
        while (true)
        {
            s->status = Connecting;
            int result = connectAndRead(s, token, saidConnected);
            if (result == 401 || result == 403)
            {
                s->status = BadToken;
                cout << "Pulsoid: the token was rejected - check " << PULSOID_TOKEN_FILE
                     << " (or make a new token on pulsoid.net/ui/keys)" << endl;
                return;   // retrying won't help with a bad token
            }
            if (result == 0) retryWait = 2.0f;   // it was working, then dropped: retry soon
            if (saidConnected) cout << "Pulsoid: connection lost, reconnecting..." << endl;
            saidConnected = false;
            this_thread::sleep_for(chrono::milliseconds((int)(retryWait * 1000)));
            retryWait = glm::min(retryWait * 2.0f, 30.0f);
        }
    }

    // returns 0 if it connected and later dropped, otherwise the http error code (or -1)
    static int connectAndRead(shared_ptr<Shared> s, const string& token, bool& saidConnected)
    {
        int result = -1;
        HINTERNET session = WinHttpOpen(L"glitchbending/1.0", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,
                                        WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
        HINTERNET connection = session ? WinHttpConnect(session, L"dev.pulsoid.net", INTERNET_DEFAULT_HTTPS_PORT, 0) : NULL;
        HINTERNET request = connection ? WinHttpOpenRequest(connection, L"GET", L"/api/v2/data/real_time?types=heart_rate",
                                                            NULL, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES,
                                                            WINHTTP_FLAG_SECURE) : NULL;
        HINTERNET socket = NULL;

        if (request && WinHttpSetOption(request, WINHTTP_OPTION_UPGRADE_TO_WEB_SOCKET, NULL, 0))
        {
            // the token goes in a header (not the address) so it doesn't end up in logs
            wstring header = L"Authorization: Bearer " + wstring(token.begin(), token.end());
            if (WinHttpSendRequest(request, header.c_str(), (DWORD)-1L, WINHTTP_NO_REQUEST_DATA, 0, 0, 0)
                && WinHttpReceiveResponse(request, NULL))
            {
                DWORD code = 0, codeSize = sizeof(code);
                WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                                    WINHTTP_HEADER_NAME_BY_INDEX, &code, &codeSize, WINHTTP_NO_HEADER_INDEX);
                if (code == 101)   // 101 = "switching to websocket", it worked
                    socket = WinHttpWebSocketCompleteUpgrade(request, 0);
                else
                    result = (int)code;
            }
        }
        if (request) WinHttpCloseHandle(request);

        if (socket)
        {
            s->status = Connected;
            if (!saidConnected) cout << "Pulsoid: connected - waiting for the watch's heart rate" << endl;
            saidConnected = true;

            string message;
            char buf[1024];
            while (true)
            {
                DWORD got = 0;
                WINHTTP_WEB_SOCKET_BUFFER_TYPE type;
                if (WinHttpWebSocketReceive(socket, buf, sizeof(buf), &got, &type) != NO_ERROR) break;
                if (type == WINHTTP_WEB_SOCKET_CLOSE_BUFFER_TYPE) break;
                message.append(buf, got);
                // long messages can arrive in pieces ("fragments"); wait for the last piece
                if (type == WINHTTP_WEB_SOCKET_UTF8_FRAGMENT_BUFFER_TYPE ||
                    type == WINHTTP_WEB_SOCKET_BINARY_FRAGMENT_BUFFER_TYPE) continue;

                float bpm = parseBpm(message);
                if (bpm > 20.0f && bpm < 250.0f)
                {
                    s->bpm = bpm;
                    s->lastReading = secondsNow();
                }
                message.clear();
            }
            WinHttpCloseHandle(socket);
            result = 0;
        }
        if (connection) WinHttpCloseHandle(connection);
        if (session) WinHttpCloseHandle(session);
        return result;
    }
};


// =====================================================================
// ----------------------- DATA COLLECTION -----------------------------
// =====================================================================
// a 12 hour session of my day. the glitch only changes in "passes":
//
//   - every hour gets a number of passes, spread evenly through the hour
//       (2 passes = one every 30 min, 3 = one every 20 min, ...)
//   - at each pass: if my AVERAGE bpm since the last pass was above 80 -> the glitch goes up
//     by GLITCH_PER_PASS. 80 or below -> nothing happens, the body stays how it is
//   - first "high" hour = 2 passes. if the next hour is high again, passes x 1.5
//       (2 -> 3 -> 4.5 -> 6.75 ... rounded to the nearest: 2, 3, 5, 7, 10 ...)
//   - an hour where no pass happened resets that back to 2 for the next high hour
//   - at the end of every hour: the hour's average bpm picks which of my 3 models to show,
//     then it saves an .obj + a screenshot, and writes a row in the spreadsheets
//
// everything in between passes is FROZEN (no wind ripples / flutter / color drift / pulse),
// so what's on screen is exactly what gets saved.

// ---- settings to fine tune ----
const float GLITCH_PER_PASS  = 0.05f;   // how much each pass adds (1.0 = fully glitched -> 20 passes)
const float HIGH_BPM         = 80.0f;   // a pass only happens when the average is ABOVE this
const int   FIRST_HOUR_PASSES = 2;      // passes in the first high hour (and after a reset)
const float STREAK_MULTIPLY  = 1.5f;    // high hour after a high hour: passes x this (2 -> 3 -> 4.5 ...)
const int   SESSION_HOURS    = 12;      // how long the session lasts
// how big the jump in the colors / contour shape is at every pass (bigger = more change)
const float SHIFT_PER_PASS   = 7.3f;
// 1.0 = real time. for TESTING only: 60 = one hour goes by every minute, 720 = 12 hours in a minute
const float TEST_SPEED       = 1.0f;
// replay speed: how many minutes of the recording get worked through per frame
// (2 = a 12 hour day takes about 6 seconds + the time to save each hour)
const float REPLAY_MINUTES_PER_FRAME = 2.0f;

// my 3 models (one .obj in each folder, with its .mtl + texture next to it):
//   model 1 = normal + 80 - 90 bpm,  model 2 = 90 - 100 bpm,  model 3 = 100+ bpm
const string STATE_MODEL_DIRS[3] = { "state_models/1_normal_80_90",
                                     "state_models/2_90_100",
                                     "state_models/3_100_plus" };
// used if a folder is still empty
const string MODEL_PATH = "merlin_bodyOBJ/merlin_body.obj";
// turns each model so it FACES the camera (degrees around the up axis).
// each scan came out of the scanner facing a different way, so each has its own angle:
//   body1 (standing) came in sideways         -> -90
//   body2 (standing) came in facing away       -> 120
//   body3 (sitting)  already faced the camera  -> 0
// if you swap in a new scan that faces the wrong way, change its number (try 90 / -90 / 180)
const float FRONT_ANGLE[3] = { -90.0f, 120.0f, 0.0f };

// which model an hour's average bpm picks: 0 = model 1, 1 = model 2, 2 = model 3
int modelForBpm(float avgBpm)
{
    if (avgBpm >= 100.0f) return 2;
    if (avgBpm >= 90.0f)  return 1;
    return 0;   // normal + 80 - 90
}

// first .obj found inside a folder (subfolders too), "" if there isn't one
string findOBJ(const string& dir)
{
    if (!filesystem::exists(dir)) return "";
    vector<string> found;
    for (const auto& entry : filesystem::recursive_directory_iterator(dir))
    {
        string ext = entry.path().extension().string();
        for (auto& c : ext) c = (char)tolower(c);
        if (entry.is_regular_file() && ext == ".obj")
            found.push_back(entry.path().generic_string());   // generic = '/' slashes
    }
    sort(found.begin(), found.end());
    return found.empty() ? "" : found[0];
}

// one of my models, loaded + measured
struct Character
{
    unique_ptr<Model> model;
    glm::vec3 center;   // middle of its bounding box
    float size;         // length of its bounding box (for placing the camera)
};

// the real clock time (seconds since 1970) when the session started.
// live: when the program was opened.  replay: the time of the first reading in the file
double g_clockStart = 0.0;

// the clock time at a point in the session, e.g. "14:05:09" (or "2026-12-08 14:05:09" with the date)
string clockAt(double sessionSeconds, bool withDate = false)
{
    time_t t = (time_t)(g_clockStart + sessionSeconds);
    tm local;
    localtime_s(&local, &t);
    char buf[32];
    strftime(buf, sizeof(buf), withDate ? "%Y-%m-%d %H:%M:%S" : "%H:%M:%S", &local);
    return buf;
}

// ---------------- reading a heart rate .csv (Pulsoid export) ----------------
// the exact layout of the file isn't known ahead of time, so this figures it out:
//   - finds the time column + the bpm column by their names (or by what the values look like)
//   - understands the usual ways a time is written:
//       2026-12-08T09:00:01.123Z   2026-12-08 09:00:01   12/08/2026 9:00:01 AM
//       09:00:01   or a unix timestamp (seconds / milliseconds since 1970)
struct HeartReading
{
    double t;    // seconds (since 1970 if the file has real dates, otherwise just a count)
    float bpm;
};

static string trimCell(string s)
{
    size_t a = s.find_first_not_of(" \t\r\n\"'\xEF\xBB\xBF");   // also drops the invisible "BOM" some files start with
    size_t b = s.find_last_not_of(" \t\r\n\"'");
    return a == string::npos ? "" : s.substr(a, b - a + 1);
}

static string lowerCase(string s)
{
    for (auto& c : s) c = (char)tolower((unsigned char)c);
    return s;
}

// splits one line of the file into its cells (handles "quoted, cells")
static vector<string> splitRow(const string& line, char delim)
{
    vector<string> cells;
    string cell;
    bool quoted = false;
    for (char ch : line)
    {
        if (ch == '"') quoted = !quoted;
        else if (ch == delim && !quoted) { cells.push_back(trimCell(cell)); cell.clear(); }
        else cell += ch;
    }
    cells.push_back(trimCell(cell));
    return cells;
}

static bool isPlainNumber(const string& s, double& v)
{
    if (s.empty()) return false;
    char* end = nullptr;
    v = strtod(s.c_str(), &end);
    return end && *end == '\0';
}

// turns a time written in the file into seconds.
//   absolute = true  -> real date + time (seconds since 1970)
//   absolute = false -> only a time of day / a count of seconds
static bool parseTime(const string& raw, double& out, bool& absolute)
{
    string s = trimCell(raw);
    if (s.empty()) return false;

    double v;
    if (isPlainNumber(s, v))
    {
        if (v > 1e11)     { out = v / 1000.0; absolute = true;  return true; }   // unix milliseconds
        if (v > 1e8)      { out = v;          absolute = true;  return true; }   // unix seconds
        if (v >= 0.0)     { out = v;          absolute = false; return true; }   // seconds from the start
        return false;
    }

    int Y, M, D, h = 0, m = 0;
    double sec = 0.0;
    char sep;
    tm when = {};
    bool gotDate = false;

    // 2026-12-08T09:00:01.123Z  /  2026-12-08 09:00:01
    if (sscanf_s(s.c_str(), "%d-%d-%d%c%d:%d:%lf", &Y, &M, &D, &sep, 1, &h, &m, &sec) == 7)
        gotDate = true;
    // 12/08/2026 9:00:01 PM  (month first, unless the first number can only be a day)
    else if (sscanf_s(s.c_str(), "%d/%d/%d %d:%d:%lf", &M, &D, &Y, &h, &m, &sec) >= 5)
    {
        if (M > 31) { int y = M; M = D; D = Y; Y = y; }   // 2026/12/08 written year first
        else if (M > 12) swap(M, D);                       // 13/08/2026 = day first
        if (Y < 100) Y += 2000;
        string up = lowerCase(s);
        if (up.find("pm") != string::npos && h < 12) h += 12;
        if (up.find("am") != string::npos && h == 12) h = 0;
        gotDate = true;
    }
    // 09:00:01 (time of day only)
    else if (sscanf_s(s.c_str(), "%d:%d:%lf", &h, &m, &sec) >= 2)
    {
        string up = lowerCase(s);
        if (up.find("pm") != string::npos && h < 12) h += 12;
        if (up.find("am") != string::npos && h == 12) h = 0;
        out = h * 3600.0 + m * 60.0 + sec;
        absolute = false;
        return true;
    }
    if (!gotDate) return false;

    when.tm_year = Y - 1900; when.tm_mon = M - 1; when.tm_mday = D;
    when.tm_hour = h; when.tm_min = m; when.tm_sec = (int)sec;
    when.tm_isdst = -1;
    double frac = sec - (int)sec;

    // a "Z" or "+01:00" / "-05:00" after the time = it's written in UTC (or with an offset)
    size_t timeStart = s.find(':');
    string tail = timeStart == string::npos ? "" : s.substr(timeStart + 4);
    size_t z = tail.find_first_of("Zz+-");
    if (z != string::npos)
    {
        double offset = 0.0;
        if (tail[z] == '+' || tail[z] == '-')
        {
            int oh = 0, om = 0;
            if (sscanf_s(tail.c_str() + z + 1, "%d:%d", &oh, &om) < 1) return false;
            if (om == 0 && oh > 99) { om = oh % 100; oh /= 100; }   // "+0100"
            offset = (oh * 3600.0 + om * 60.0) * (tail[z] == '-' ? -1.0 : 1.0);
        }
        out = (double)_mkgmtime(&when) - offset + frac;
    }
    else
        out = (double)mktime(&when) + frac;   // no zone written = this computer's local time
    absolute = true;
    return true;
}

// reads the whole file. returns false (and says why) if it can't make sense of it.
// startEpoch = real clock time of the first reading (or local midnight + time of day)
bool loadHeartCSV(const string& path, vector<HeartReading>& readings, double& startEpoch)
{
    readings.clear();
    ifstream file(path);
    if (!file) { cout << "REPLAY: can't open " << path << endl; return false; }

    vector<string> lines;
    string line;
    while (getline(file, line))
        if (!trimCell(line).empty()) lines.push_back(line);
    if (lines.size() < 2) { cout << "REPLAY: the file is empty" << endl; return false; }

    // which character separates the columns: , ; or tab (whichever the first line has most of)
    char delim = ',';
    size_t best = 0;
    for (char d : { ',', ';', '\t' })
    {
        size_t n = count(lines[0].begin(), lines[0].end(), d);
        if (n > best) { best = n; delim = d; }
    }

    // is the first line column names? (yes if none of its cells is a number or a time)
    vector<string> first = splitRow(lines[0], delim);
    bool hasHeader = true;
    for (auto& cell : first)
    {
        double v, t; bool abs;
        if (isPlainNumber(cell, v) || parseTime(cell, t, abs)) { hasHeader = false; break; }
    }

    int timeCol = -1, bpmCol = -1;
    if (hasHeader)
    {
        // by name. bpm first, so a column like "heart_rate_time" doesn't get used as bpm.
        // pulsoid's export: "beats_per_minute","unix_millis","date_time_utc","date_time_America/New_York"
        // (unix_millis is picked first: it's the exact moment, with no time zone confusion)
        const char* bpmNames[]  = { "beats_per_minute", "bpm", "beats", "heart", "pulse", "hr", "rate", "value" };
        const char* timeNames[] = { "unix_millis", "unix", "timestamp", "measured", "utc", "time", "date", "created" };
        for (auto name : bpmNames)
        {
            for (int c = 0; c < (int)first.size() && bpmCol < 0; c++)
                if (lowerCase(first[c]).find(name) != string::npos) bpmCol = c;
            if (bpmCol >= 0) break;
        }
        for (auto name : timeNames)
        {
            for (int c = 0; c < (int)first.size() && timeCol < 0; c++)
                if (c != bpmCol && lowerCase(first[c]).find(name) != string::npos) timeCol = c;
            if (timeCol >= 0) break;
        }
    }

    // not found by name: look at the first row of values
    vector<string> sample = splitRow(lines[hasHeader ? 1 : 0], delim);
    if (timeCol < 0)
        for (int c = 0; c < (int)sample.size() && timeCol < 0; c++)
        {
            double t, v; bool abs;
            bool looksLikeTime = sample[c].find(':') != string::npos || sample[c].find('-') != string::npos
                              || (isPlainNumber(sample[c], v) && v > 1e8);
            if (c != bpmCol && looksLikeTime && parseTime(sample[c], t, abs)) timeCol = c;
        }
    if (bpmCol < 0)
        for (int c = 0; c < (int)sample.size() && bpmCol < 0; c++)
        {
            double v;
            if (c != timeCol && isPlainNumber(sample[c], v) && v >= 25.0 && v <= 250.0) bpmCol = c;
        }
    if (timeCol < 0 || bpmCol < 0)
    {
        cout << "REPLAY: couldn't find the " << (timeCol < 0 ? "time" : "bpm") << " column in " << path
             << "\n  first line: " << lines[0] << endl;
        return false;
    }

    // read every row
    bool anyAbsolute = false, anyRelative = false;
    int skipped = 0;
    double dayShift = 0.0, lastRaw = -1.0;
    for (size_t i = hasHeader ? 1 : 0; i < lines.size(); i++)
    {
        vector<string> cells = splitRow(lines[i], delim);
        double t, bpm; bool abs = false;
        if ((int)cells.size() <= max(timeCol, bpmCol) || !parseTime(cells[timeCol], t, abs)
            || !isPlainNumber(cells[bpmCol], bpm) || bpm < 25.0 || bpm > 250.0)
        {
            skipped++;
            continue;
        }
        if (abs) anyAbsolute = true; else anyRelative = true;
        // time-of-day only: going past midnight starts again at 00:00, so add a day
        if (!abs)
        {
            if (lastRaw >= 0.0 && t + 12 * 3600.0 < lastRaw) dayShift += 86400.0;
            lastRaw = t;
            t += dayShift;
        }
        readings.push_back({ t, (float)bpm });
    }
    if (readings.empty()) { cout << "REPLAY: no usable rows in " << path << endl; return false; }
    if (anyAbsolute && anyRelative) cout << "REPLAY: warning - the file mixes full dates and plain times" << endl;

    sort(readings.begin(), readings.end(), [](const HeartReading& a, const HeartReading& b) { return a.t < b.t; });

    // when the session started on the clock
    if (anyAbsolute)
        startEpoch = readings.front().t;
    else
    {
        // only times of day: put them on today's date
        time_t now = time(nullptr);
        tm midnight;
        localtime_s(&midnight, &now);
        midnight.tm_hour = midnight.tm_min = midnight.tm_sec = 0;
        startEpoch = (double)mktime(&midnight) + readings.front().t;
    }

    double sum = 0.0;
    for (auto& r : readings) sum += r.bpm;
    double span = readings.back().t - readings.front().t;
    cout << "REPLAY: read " << readings.size() << " readings from " << path << "\n"
         << "  time column: \"" << (hasHeader ? first[timeCol] : "#" + to_string(timeCol + 1)) << "\""
         << ", bpm column: \"" << (hasHeader ? first[bpmCol] : "#" + to_string(bpmCol + 1)) << "\"\n"
         << "  length: " << (int)(span / 3600) << "h " << ((int)(span / 60) % 60) << "m"
         << ", average " << (int)(sum / readings.size()) << " bpm"
         << (skipped ? ", skipped " + to_string(skipped) + " row(s) it couldn't read" : "") << endl;
    return true;
}

// a file dragged onto the window (picked up by the main loop)
string g_droppedFile;
void drop_callback(GLFWwindow*, int count, const char** paths)
{
    if (count > 0) g_droppedFile = paths[0];
}

// seconds -> "1:05:09"
string hms(double seconds)
{
    int s = (int)max(seconds, 0.0);
    char buf[24];
    snprintf(buf, sizeof(buf), "%d:%02d:%02d", s / 3600, (s / 60) % 60, s % 60);
    return buf;
}

// averages the bpm over a stretch of time. each reading counts for how long it lasted,
// so the result is a true "average over those minutes" (moments with no watch data are skipped)
struct BpmAverage
{
    double sum = 0.0, seconds = 0.0;
    float lowest = 1e9f, highest = 0.0f;

    void add(float bpm, double dt)
    {
        sum += bpm * dt;
        seconds += dt;
        lowest = min(lowest, bpm);
        highest = max(highest, bpm);
    }
    bool  hasData() const { return seconds > 0.0; }
    float average() const { return hasData() ? (float)(sum / seconds) : 0.0f; }
    void  reset() { *this = BpmAverage(); }
};

// writes rows to a .csv spreadsheet (opens in Excel / Google Sheets).
// every row is saved to disk straight away, so nothing is lost if the program closes
struct Sheet
{
    ofstream file;
    void open(const string& path, const string& header)
    {
        if (file.is_open()) file.close();   // a new session starts a new file
        file.open(path);
        file << header << "\n";
        file.flush();
    }
    void row(const string& line)
    {
        file << line << "\n";
        file.flush();
    }
};

// number -> text with 1 decimal ("" if there's no data)
string num1(float v, bool valid = true)
{
    if (!valid) return "";
    char buf[32];
    snprintf(buf, sizeof(buf), "%.1f", v);
    return buf;
}


int main(int argc, char** argv)
{
    glfwInit();

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);

    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "data glitchbending", NULL, NULL);
    if (window == NULL)
    {
        cout << "Failed to create GLFW window :(" << endl;
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetScrollCallback(window, scroll_callback);
    glfwSetDropCallback(window, drop_callback);   // drag a .csv onto the window = replay it

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        cout << "Failed to initialize GLAD" << endl;
        return -1;
    }

    glEnable(GL_DEPTH_TEST);

    // transparency: lets faces fade out gradually + tails fade towards their tips
    // (new color * its alpha) + (what's already there * (1 - alpha))
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // ---- load my 3 models ----
    Character models[3];
    unsigned int mostTriangles = 0;   // the export buffer has to fit the biggest one
    for (int i = 0; i < 3; i++)
    {
        string path = findOBJ(STATE_MODEL_DIRS[i]);
        if (path.empty())
        {
            // empty folder: use model 1 (or merlin if model 1 is missing too)
            path = (i > 0 && models[0].model) ? models[0].model->sourcePath : MODEL_PATH;
            cout << "No .obj in " << STATE_MODEL_DIRS[i] << "/ yet - model " << (i + 1) << " uses " << path << endl;
        }
        models[i].model = make_unique<Model>(path);
        if (models[i].model->triangleCount == 0)
        {
            cout << "Model " << (i + 1) << " failed to load: " << path << endl;
            glfwTerminate();
            return -1;
        }
        models[i].center = (models[i].model->minBound + models[i].model->maxBound) * 0.5f;
        models[i].size = glm::length(models[i].model->maxBound - models[i].model->minBound);
        mostTriangles = glm::max(mostTriangles, models[i].model->triangleCount);
        cout << "Model " << (i + 1) << ": " << path << " (" << models[i].model->triangleCount << " triangles)" << endl;
    }
    int currentModel = 0;   // starts on model 1 (normal)

    // reads the 3 files + compiles them on the gpu + links them into one program
    Shader shader("shaders/glitch.vert", "shaders/glitch.frag", "shaders/glitch.geom");

    // ---- for exporting the glitched model ----
    // tell the shader program which geometry shader outputs to save into a buffer,
    // then re-link it (this has to be set before linking)
    const char* captured[] = { "gl_Position", "gTexCoords", "gFaceTint", "gAlpha" };
    glTransformFeedbackVaryings(shader.ID, 4, captured, GL_INTERLEAVED_ATTRIBS);
    glLinkProgram(shader.ID);

    // buffer big enough for every triangle (3 corners * 11 floats each)
    unsigned int feedbackBuffer;
    glGenBuffers(1, &feedbackBuffer);
    glBindBuffer(GL_TRANSFORM_FEEDBACK_BUFFER, feedbackBuffer);
    glBufferData(GL_TRANSFORM_FEEDBACK_BUFFER, (size_t)mostTriangles * 3 * 11 * sizeof(float), NULL, GL_DYNAMIC_READ);
    glBindBuffer(GL_TRANSFORM_FEEDBACK_BUFFER, 0);

    // ---- heart rate (live mode) ----
    PulsoidWatch watch;   // heart rate from the watch through pulsoid (needs internet + pulsoid_token.txt)
    float shownBpm = 0.0f;  // latest reading, for the window title
    int lastSource = -1;    // so the console only says something when the watch connects / drops

    // ---- the session ----
    // LIVE   = a timer starts when the program opens, bpm comes from the watch as it happens
    // REPLAY = bpm comes from a pulsoid .csv export; the whole day gets run through in a few seconds
    enum class Mode { Live, Replay };
    Mode mode = Mode::Live;
    vector<HeartReading> replayData;
    size_t replayIndex = 0;     // next reading to feed in
    double replayHold = 30.0;   // how long one reading counts for (longer gaps = no data)
    string replayName;

    string sessionDir;
    Sheet hoursSheet, passesSheet, minutesSheet;
    float colorSeed = 0.0f;     // different contour shape per session (same file = same shape)

    float glitch = 0.0f;        // 0.0 = clean body, 1.0 = fully glitched. ONLY changes at a pass
    int passesDone = 0;         // every pass that actually happened (drives the frozen colors / shape)
    int hour = 0;               // which hour we're in (0 = the first)
    float streakPasses = (float)FIRST_HOUR_PASSES;   // unrounded, so 4.5 x 1.5 = 6.75 stays exact
    int hourPasses = FIRST_HOUR_PASSES;   // passes in THIS hour (rounded)
    int hourSlot = 0;                     // which of this hour's passes is next (0 = first)
    int hourPassesDone = 0;
    bool sessionDone = false;
    double sessionTime = 0.0;   // how far into the session (seconds) everything has been worked out

    BpmAverage sinceLastPass, thisHour, thisMinute;
    int minute = 0;

    // when the next pass is, in session seconds
    auto nextPassTime = [&]() {
        return hour * 3600.0 + (hourSlot + 1) * (3600.0 / hourPasses);
    };

    // centers model i and turns it to face the camera
    auto facingFront = [&](int i) {
        glm::mat4 m = glm::rotate(glm::mat4(1.0f), glm::radians(FRONT_ANGLE[i]), glm::vec3(0.0f, 1.0f, 0.0f));
        return glm::translate(m, -models[i].center);
    };

    // draws the current model with the glitch frozen at the current pass
    auto drawBody = [&](const glm::mat4& projection, const glm::mat4& view, const glm::mat4& model) {
        Character& c = models[currentModel];
        // faces only start disappearing once the glitch is past 30%
        // (so first the corners start moving, THEN pieces go missing).
        // 30% -> 0 deleted, 100% -> maxDelete deleted, so the body never fully disappears
        const float maxDelete = 0.15f;
        float deleteAmount = glm::clamp((glitch - 0.3f) / 0.7f, 0.0f, 1.0f) * maxDelete;

        shader.use();
        shader.setMat4("projection", projection);
        shader.setMat4("view", view);
        shader.setMat4("model", model);
        // frozen "time": only jumps at a pass, so colors / contour / tail ripples shift once per pass
        shader.setFloat("time", passesDone * SHIFT_PER_PASS);
        // whole number = which "beat" the random picks use (re-shuffles once per pass).
        // the + 0.75 puts the heartbeat pulse at its resting point (no push out)
        shader.setFloat("beatPhase", passesDone + 0.75f);
        shader.setFloat("bpm", shownBpm);
        shader.setInt("bpmState", currentModel);
        shader.setFloat("deleteAmount", deleteAmount);
        shader.setFloat("glitch", glitch);
        shader.setFloat("seed", colorSeed);
        shader.setFloat("modelSize", c.size);    // so flying pieces travel a distance that fits the body
        shader.setVec3("modelCenter", c.center); // so petals can break off in patches across the body
        c.model->Draw(shader);
    };

    // the fixed front view every hourly save uses (so the snapshots line up with each other)
    auto saveHour = [&](int hourNumber) {
        int w, h;
        glfwGetFramebufferSize(window, &w, &h);
        if (w == 0 || h == 0) { w = SCR_WIDTH; h = SCR_HEIGHT; }
        Character& c = models[currentModel];
        glm::mat4 projection = glm::perspective(glm::radians(45.0f), (float)w / (float)h, 0.01f, c.size * 10.0f);
        glm::mat4 view = glm::lookAt(glm::vec3(0.0f, 0.0f, c.size * 1.2f), glm::vec3(0.0f), glm::vec3(0.0f, 1.0f, 0.0f));
        glm::mat4 model = facingFront(currentModel);

        glViewport(0, 0, w, h);
        glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        drawBody(projection, view, model);

        char name[32];
        snprintf(name, sizeof(name), "hour_%02d", hourNumber);
        saveScreenshot(w, h, sessionDir + "/" + name + "_screenshot.jpg");
        exportGlitchedOBJ(*c.model, shader, feedbackBuffer, projection * view, passesDone * SHIFT_PER_PASS, glitch, sessionDir, string(name) + "_model");
        return string(name);
    };

    // a pass time has come: check the average since the last one
    auto doPass = [&]() {
        double when = nextPassTime();
        bool hasData = sinceLastPass.hasData();
        float avg = sinceLastPass.average();
        bool happens = hasData && avg > HIGH_BPM;
        if (happens)
        {
            glitch = glm::min(glitch + GLITCH_PER_PASS, 1.0f);
            passesDone++;
            hourPassesDone++;
        }
        passesSheet.row(to_string(hour + 1) + "," + to_string(hourSlot + 1) + "," + clockAt(when) + ","
                        + hms(when) + "," + num1(avg, hasData) + "," + (happens ? "yes" : "no")
                        + "," + num1(glitch * 100.0f) + "%");
        cout << "[" << clockAt(when) << "] hour " << (hour + 1) << " pass " << (hourSlot + 1) << "/" << hourPasses
             << ": avg " << (hasData ? num1(avg) + " bpm" : "no heart rate data")
             << (happens ? " -> GLITCH PASS" : " -> no change") << " (glitch " << (int)(glitch * 100.0f) << "%)" << endl;
        sinceLastPass.reset();
        hourSlot++;
    };

    // the hour is over: pick the model, save, write the row, set up the next hour
    auto endHour = [&]() {
        bool hasData = thisHour.hasData();
        float avg = thisHour.average();
        if (hasData) currentModel = modelForBpm(avg);
        string name = saveHour(hour + 1);
        bool wasHigh = hourPassesDone > 0;   // an hour counts if at least one pass happened in it

        hoursSheet.row(to_string(hour + 1) + "," + clockAt(hour * 3600.0, true) + "," + clockAt((hour + 1) * 3600.0, true) + ","
                       + num1(avg, hasData) + "," + num1(thisHour.lowest, hasData) + "," + num1(thisHour.highest, hasData) + ","
                       + num1((float)(thisHour.seconds / 60.0)) + "," + to_string(hourPasses) + "," + to_string(hourPassesDone) + ","
                       + (wasHigh ? "yes" : "no") + "," + num1(glitch * 100.0f) + "%," + to_string(currentModel + 1) + ","
                       + name + "_model.obj," + name + "_screenshot.jpg");
        cout << "[" << clockAt((hour + 1) * 3600.0) << "] HOUR " << (hour + 1) << " done: avg "
             << (hasData ? num1(avg) + " bpm" : "no heart rate data")
             << ", " << hourPassesDone << "/" << hourPasses << " passes, model " << (currentModel + 1)
             << ", glitch " << (int)(glitch * 100.0f) << "% - saved " << name << endl;

        // how many passes next hour gets:
        //   this hour was high -> x 1.5 (keeps growing while the streak lasts)
        //   this hour was calm -> back to the initial 2
        streakPasses = wasHigh ? streakPasses * STREAK_MULTIPLY : (float)FIRST_HOUR_PASSES;

        hour++;
        hourPasses = max(1, (int)lround(streakPasses));   // round to the nearest whole pass
        hourSlot = 0;
        hourPassesDone = 0;
        thisHour.reset();
        if (hour >= SESSION_HOURS)
        {
            sessionDone = true;
            cout << "SESSION DONE (" << SESSION_HOURS << " hours). everything is in " << sessionDir << endl;
        }
        else
            cout << "Hour " << (hour + 1) << ": " << hourPasses << " passes (one every "
                 << hms(3600.0 / hourPasses).substr(2) << ")" << endl;
    };

    // one row of the bpm-per-minute sheet
    auto endMinute = [&]() {
        bool has = thisMinute.hasData();
        double when = (minute + 1) * 60.0;
        minutesSheet.row(to_string(minute + 1) + "," + clockAt(when) + "," + hms(when) + ","
                         + num1(thisMinute.average(), has) + "," + num1(thisMinute.lowest, has) + "," + num1(thisMinute.highest, has));
        thisMinute.reset();
        minute++;
    };

    // works through every minute row / pass / hour that's due up to session time t, in order
    auto advanceTo = [&](double t) {
        while (!sessionDone)
        {
            double nextMinute = (minute + 1) * 60.0, nextPass = nextPassTime();
            if (min(nextMinute, nextPass) > t) break;
            if (nextMinute <= nextPass) endMinute();
            else
            {
                doPass();
                if (hourSlot >= hourPasses) endHour();
            }
        }
        sessionTime = max(sessionTime, t);
    };

    // the heart rate was `bpm` from session time `from` to `to` (hasData = false: no reading then).
    // it's split exactly at every minute / pass so each bit of time counts towards the right average
    auto feed = [&](bool hasData, float bpm, double from, double to) {
        advanceTo(from);
        double t = from;
        while (t < to && !sessionDone)
        {
            double boundary = min((minute + 1) * 60.0, nextPassTime());
            double segEnd = min(to, boundary);
            if (hasData && segEnd > t)
            {
                sinceLastPass.add(bpm, segEnd - t);
                thisHour.add(bpm, segEnd - t);
                thisMinute.add(bpm, segEnd - t);
            }
            t = segEnd;
            advanceTo(t);
        }
    };

    // starts a fresh session (new folder + spreadsheets, clean body, model 1)
    auto startSession = [&](Mode newMode, const string& label) {
        mode = newMode;
        sessionDir = CAPTURE_DIR + "/" + label + "_" + timestamp();
        filesystem::create_directories(sessionDir);
        hoursSheet.open(sessionDir + "/hours.csv",
            "hour,start_time,end_time,avg_bpm,lowest_bpm,highest_bpm,minutes_with_heart_data,"
            "passes_scheduled,passes_done,counts_as_high_hour,glitch_after,model,obj_file,screenshot_file");
        passesSheet.open(sessionDir + "/passes.csv",
            "hour,pass,clock_time,session_time,avg_bpm_since_last_pass,pass_happened,glitch_after");
        minutesSheet.open(sessionDir + "/bpm_per_minute.csv",
            "minute,clock_time,session_time,avg_bpm,lowest_bpm,highest_bpm");

        glitch = 0.0f; passesDone = 0; hour = 0;
        streakPasses = (float)FIRST_HOUR_PASSES; hourPasses = FIRST_HOUR_PASSES;
        hourSlot = 0; hourPassesDone = 0; sessionDone = false; sessionTime = 0.0;
        sinceLastPass.reset(); thisHour.reset(); thisMinute.reset(); minute = 0;
        currentModel = 0;
        camYaw = 0.0f; camPitch = 0.0f; camZoom = 1.0f; camPan = glm::vec3(0.0f);

        cout << (mode == Mode::Live ? "LIVE session" : "REPLAY session") << " starting at "
             << clockAt(0.0, true) << " - saving to " << sessionDir << endl;
        cout << "Hour 1: " << hourPasses << " passes (one every " << hms(3600.0 / hourPasses).substr(2) << ")" << endl;
    };

    // loads a pulsoid .csv and starts replaying it
    auto startReplay = [&](const string& path) {
        vector<HeartReading> data;
        double startEpoch = 0.0;
        if (!loadHeartCSV(path, data, startEpoch)) return false;

        // the session starts at the first reading. times become "seconds since the first reading"
        double t0 = data.front().t;
        for (auto& r : data) r.t -= t0;

        // how long one reading counts for: a few times the usual gap between readings
        // (pulsoid sends one about every 5 seconds). a longer gap = no data for that stretch
        vector<double> gaps;
        for (size_t i = 1; i < data.size(); i++) gaps.push_back(data[i].t - data[i - 1].t);
        double typical = 5.0;
        if (!gaps.empty())
        {
            nth_element(gaps.begin(), gaps.begin() + gaps.size() / 2, gaps.end());
            typical = gaps[gaps.size() / 2];
        }
        replayHold = glm::clamp(typical * 3.0, 30.0, 300.0);

        replayData = move(data);
        replayIndex = 0;
        replayName = filesystem::path(path).filename().string();
        g_clockStart = startEpoch;
        colorSeed = (float)fmod(startEpoch, 1000.0) / 10.0f;   // same file -> same look every replay
        startSession(Mode::Replay, "replay_" + filesystem::path(path).stem().string().substr(0, 40));
        return true;
    };

    // ---- start: replay if a .csv was given (replay.bat / dragged onto the exe), otherwise live ----
    if (argc > 1 && startReplay(argv[1])) {}
    else
    {
        if (argc > 1) cout << "Couldn't replay " << argv[1] << " - starting a LIVE session instead" << endl;
        random_device rd;
        colorSeed = (float)(rd() % 1000) / 10.0f;   // 0.0 - 99.9
        g_clockStart = (double)time(nullptr);
        startSession(Mode::Live, "session");
        watch.start();
    }
    if (TEST_SPEED != 1.0f && mode == Mode::Live) cout << "TEST MODE: time runs " << TEST_SPEED << "x faster" << endl;
    cout << "(drag a pulsoid .csv onto this window at any time to replay it instead)" << endl;

    // ---- mouse camera state (only for looking around; the saves always use the front view) ----
    double lastMouseX, lastMouseY;
    glfwGetCursorPos(window, &lastMouseX, &lastMouseY);

    double liveStart = glfwGetTime();
    string lastTitle;

    while (!glfwWindowShouldClose(window))
    {
        // ---- time ----
        double nowReal = glfwGetTime();

        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
            glfwSetWindowShouldClose(window, true);

        // ---- a .csv was dragged onto the window: replay it ----
        if (!g_droppedFile.empty())
        {
            string path = g_droppedFile;
            g_droppedFile.clear();
            if (mode == Mode::Live && !sessionDone)
                cout << "Ending the live session at hour " << (hour + 1) << " (saved so far in " << sessionDir << ")" << endl;
            startReplay(path);
        }

        bool fromWatch = false;
        if (mode == Mode::Live)
        {
            // ---- heart rate from the watch ----
            // only real readings count towards the averages. if the watch drops out, that time is skipped
            double elapsed = (nowReal - liveStart) * TEST_SPEED;   // session time in seconds
            fromWatch = watch.fresh();
            if (fromWatch) shownBpm = watch.bpm();
            if (!sessionDone) feed(fromWatch, shownBpm, sessionTime, elapsed);

            bool watchOnline = watch.status() == PulsoidWatch::Connected;
            int source = fromWatch ? 2 : (watchOnline ? 1 : 0);
            if (source != lastSource)
            {
                if (source == 0) cout << "WATCH ERROR: not connected to Pulsoid - check the internet + pulsoid_token.txt" << endl;
                if (source == 1) cout << "WATCH ERROR: no heart rate - check the watch is on + the Pulsoid app is running" << endl;
                if (source == 2) cout << "Watch heart rate is live" << endl;
                lastSource = source;
            }
        }
        else if (!sessionDone)
        {
            // ---- heart rate from the file ----
            // works through REPLAY_MINUTES_PER_FRAME of the recording every frame, so you can watch it go
            double frameEnd = sessionTime + REPLAY_MINUTES_PER_FRAME * 60.0;
            while (!sessionDone && sessionTime < frameEnd)
            {
                if (replayIndex >= replayData.size())
                {
                    // the recording is over: finish the hour it ended in, then stop
                    int endedIn = hour + 1;
                    feed(false, 0.0f, sessionTime, (hour + 1) * 3600.0);
                    if (!sessionDone)
                    {
                        sessionDone = true;
                        cout << "REPLAY DONE: the recording ended during hour " << endedIn
                             << ". everything is in " << sessionDir << endl;
                    }
                    break;
                }
                const HeartReading& r = replayData[replayIndex];
                double next = replayIndex + 1 < replayData.size() ? replayData[replayIndex + 1].t : r.t + replayHold;
                double held = min(next, r.t + replayHold);
                shownBpm = r.bpm;
                feed(false, 0.0f, sessionTime, r.t);   // any gap before this reading = no data
                feed(true, r.bpm, r.t, held);           // this reading counts until the next one
                replayIndex++;
            }
        }

        // ---- window title: where the session is at ----
        string title = string("data glitchbending | ") + (mode == Mode::Replay ? "REPLAY " + replayName + " | " : "");
        if (sessionDone)
            title += "DONE | glitch " + to_string((int)(glitch * 100.0f)) + "% | model " + to_string(currentModel + 1);
        else if (mode == Mode::Replay)
            title += clockAt(sessionTime) + " | hour " + to_string(hour + 1) + "/" + to_string(SESSION_HOURS)
                   + " | " + to_string((int)shownBpm) + " bpm | glitch " + to_string((int)(glitch * 100.0f))
                   + "% | model " + to_string(currentModel + 1);
        else
            title += hms(sessionTime) + " | hour " + to_string(hour + 1) + "/" + to_string(SESSION_HOURS)
                   + " | next pass in " + hms(nextPassTime() - sessionTime) + " (" + to_string(hourSlot + 1) + " of " + to_string(hourPasses) + ")"
                   + " | " + (fromWatch ? to_string((int)shownBpm) + " bpm"
                              : string(watch.status() == PulsoidWatch::Connected ? "WATCH NOT SENDING" : "WATCH NOT CONNECTED"))
                   + " | glitch " + to_string((int)(glitch * 100.0f)) + "% | model " + to_string(currentModel + 1);
        if (title != lastTitle) { glfwSetWindowTitle(window, title.c_str()); lastTitle = title; }

        // ---- draw (live view you can look around in) ----
        glClearColor(1.0f, 1.0f, 1.0f, 1.0f);   // white background
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        int w, h;
        glfwGetFramebufferSize(window, &w, &h);
        if (w == 0 || h == 0) { glfwPollEvents(); continue; }   // minimized
        glViewport(0, 0, w, h);
        Character& c = models[currentModel];

        glm::mat4 projection = glm::perspective(glm::radians(45.0f), (float)w / (float)h, 0.01f, c.size * 10.0f);

        // ---- mouse camera ----
        //   left drag  = rotate around the body
        //   right drag = pan (slide the view)
        //   scroll     = zoom (see scroll_callback)
        //   C          = reset camera (back to the front view)
        double mouseX, mouseY;
        glfwGetCursorPos(window, &mouseX, &mouseY);
        float dx = (float)(mouseX - lastMouseX);
        float dy = (float)(mouseY - lastMouseY);
        lastMouseX = mouseX;
        lastMouseY = mouseY;

        if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS)
        {
            camYaw   -= dx * 0.005f;
            camPitch += dy * 0.005f;
            camPitch = glm::clamp(camPitch, -1.5f, 1.5f);
        }

        float camDist = c.size * 1.2f * camZoom;
        glm::vec3 camDir = glm::vec3(cos(camPitch) * sin(camYaw),
                                     sin(camPitch),
                                     cos(camPitch) * cos(camYaw));
        glm::vec3 camRight = glm::normalize(glm::cross(glm::vec3(0.0f, 1.0f, 0.0f), camDir));
        glm::vec3 camUp    = glm::cross(camDir, camRight);

        if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS)
        {
            float panSpeed = camDist * 0.001f;
            camPan += (-dx * camRight + dy * camUp) * panSpeed;
        }

        if (glfwGetKey(window, GLFW_KEY_C) == GLFW_PRESS)
        {
            camYaw = 0.0f; camPitch = 0.0f; camZoom = 1.0f; camPan = glm::vec3(0.0f);
        }

        glm::mat4 view = glm::lookAt(camPan + camDir * camDist, camPan, camUp);
        // no spinning: the body stays centered, facing forward
        glm::mat4 model = facingFront(currentModel);

        drawBody(projection, view, model);

        // S = extra screenshot,  D = extra 3D model of exactly this view (saved in the session folder)
        if (keyPressed(window, GLFW_KEY_S)) saveScreenshot(w, h, sessionDir + "/extra_screenshot_" + timestamp() + ".jpg");
        if (keyPressed(window, GLFW_KEY_D)) exportGlitchedOBJ(*c.model, shader, feedbackBuffer, projection * view, passesDone * SHIFT_PER_PASS, glitch, sessionDir);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    if (!sessionDone)
        cout << "Closed early at " << hms(sessionTime) << " (hour " << (hour + 1)
             << "). everything up to now is in " << sessionDir << endl;
    glfwTerminate();
    return 0;
}
