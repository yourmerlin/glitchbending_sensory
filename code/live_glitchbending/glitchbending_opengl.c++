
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

#define STBI_MSC_SECURE_CRT
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <stb_image_write.h>
using namespace std;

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

float camFar = 0.0f;
float camPitch = 0.0f;
float camZoom = 1.0f;
glm::vec3 camPan = glm::vec3(0.0f);

void scroll_callback(GLFWwindow* window, double xoffset, double yoffset)
{
    camZoom *= (yoffset > 0) ? 0.9f : 1.1f;
    camZoom = glm::clamp(camZoom, 0.05f, 5.0f);
}

bool keyPressed(GLFWwindow* window, int key)
{
    static bool wasDown[GLFW_KEY_LAST + 1] = {};
    bool down = glfwGetKey(window, key) == GLFW_PRESS;
    bool pressed = down && !wasDown[key];
    wasDown[key] = down;
    return pressed;
}

// F11: fullscreen on / off, on whichever monitor the window is mostly on
// (with 2 screens: drag the window onto the one you want, then press F11)
void toggleFullscreen(GLFWwindow* window)
{
    static int savedX = 100, savedY = 100, savedW = SCR_WIDTH, savedH = SCR_HEIGHT;
    if (glfwGetWindowMonitor(window))
    {
        // back to a normal window, where it was before
        glfwSetWindowMonitor(window, NULL, savedX, savedY, savedW, savedH, 0);
        return;
    }
    glfwGetWindowPos(window, &savedX, &savedY);
    glfwGetWindowSize(window, &savedW, &savedH);

    // find the monitor the middle of the window is on
    int count;
    GLFWmonitor** monitors = glfwGetMonitors(&count);
    GLFWmonitor* target = glfwGetPrimaryMonitor();
    int cx = savedX + savedW / 2, cy = savedY + savedH / 2;
    for (int i = 0; i < count; i++)
    {
        int mx, my;
        glfwGetMonitorPos(monitors[i], &mx, &my);
        const GLFWvidmode* m = glfwGetVideoMode(monitors[i]);
        if (cx >= mx && cx < mx + m->width && cy >= my && cy < my + m->height) { target = monitors[i]; break; }
    }
    const GLFWvidmode* mode = glfwGetVideoMode(target);
    glfwSetWindowMonitor(window, target, 0, 0, mode->width, mode->height, mode->refreshRate);
}

const string CAPTURE_DIR = "captures";
const string CHARACTER_DIR = "character_objs";
// used only if character_objs has no .obj files in it yet
const string MODEL_PATH = "merlin_bodyOBJ/merlin_body.obj";

// finds every .obj in CHARACTER_DIR, sorted by path so the order stays the same every run
vector<string> findCharacterOBJs()
{
    vector<string> paths;
    if (filesystem::exists(CHARACTER_DIR))
    {
        for (const auto& entry : filesystem::recursive_directory_iterator(CHARACTER_DIR))
        {
            string ext = entry.path().extension().string();
            for (auto& c : ext) c = (char)tolower(c);
            if (entry.is_regular_file() && ext == ".obj")
                paths.push_back(entry.path().generic_string());   
        }
    }
    sort(paths.begin(), paths.end());
    if (paths.empty())
    {
        cout << "No .obj files in " << CHARACTER_DIR << "/ yet - using " << MODEL_PATH << endl;
        paths.push_back(MODEL_PATH);
    }
    return paths;
}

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

void saveScreenshot(int w, int h)
{
    filesystem::create_directories(CAPTURE_DIR);
    string path = CAPTURE_DIR + "/screenshot_" + timestamp() + ".jpg";

    vector<unsigned char> pixels((size_t)w * h * 3);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);     
    glReadBuffer(GL_BACK);                   
    glReadPixels(0, 0, w, h, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());

    stbi_flip_vertically_on_write(1);
    if (stbi_write_jpg(path.c_str(), w, h, 3, pixels.data(), 95))
        cout << "Saved screenshot: " << path << endl;
    else
        cout << "Screenshot failed :(" << endl;
}

class VideoRecorder
{
public:
    bool recording = false;
    const int FPS = 30;   

    void toggle(int w, int h, float now)
    {
        if (recording) stop();
        else start(w, h, now);
    }

    void capture(int w, int h, float now)
    {
        if (!recording) return;

        if (w != width || h != height)
        {
            cout << "Window resized, recording stopped" << endl;
            stop();
            return;
        }

        if (now < nextFrameTime) return;

        glPixelStorei(GL_PACK_ALIGNMENT, 1);
        glReadBuffer(GL_BACK);
        glReadPixels(0, 0, w, h, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());

        while (now >= nextFrameTime)
        {
            fwrite(pixels.data(), 1, pixels.size(), pipe);
            nextFrameTime += 1.0f / FPS;
            frames++;
        }
    }

    void stop()
    {
        if (!recording) return;
        _pclose(pipe);   
        pipe = nullptr;
        recording = false;
        cout << "Saved video: " << path << " (" << frames / FPS << " seconds)" << endl;
    }

    ~VideoRecorder() { stop(); }

private:
    FILE* pipe = nullptr;
    int width = 0, height = 0;
    float nextFrameTime = 0.0f;
    int frames = 0;
    string path;
    vector<unsigned char> pixels;

    static string findFFmpeg()
    {
        char* localAppData = nullptr;
        size_t len = 0;
        _dupenv_s(&localAppData, &len, "LOCALAPPDATA");
        string wingetLink = localAppData ? string(localAppData) + "\\Microsoft\\WinGet\\Links\\ffmpeg.exe" : "";
        free(localAppData);
        if (!wingetLink.empty() && filesystem::exists(wingetLink)) return "\"" + wingetLink + "\"";


        if (!wingetLink.empty())
        {
            filesystem::path packages = filesystem::path(wingetLink).parent_path().parent_path() / "Packages";
            error_code ec;
            for (auto& pkg : filesystem::directory_iterator(packages, ec))
            {
                if (pkg.path().filename().string().rfind("Gyan.FFmpeg", 0) != 0) continue;
                for (auto& build : filesystem::directory_iterator(pkg.path(), ec))
                {
                    filesystem::path exe = build.path() / "bin" / "ffmpeg.exe";
                    if (filesystem::exists(exe)) return "\"" + exe.string() + "\"";
                }
            }
        }

        if (system("where ffmpeg >nul 2>nul") == 0) return "ffmpeg";
        return "";  
    }

    void start(int w, int h, float now)
    {
        string ffmpeg = findFFmpeg();
        if (ffmpeg.empty())
        {
            cout << "Can't record: ffmpeg isn't installed. In a terminal run:  winget install Gyan.FFmpeg" << endl;
            return;
        }
        filesystem::create_directories(CAPTURE_DIR);
        path = CAPTURE_DIR + "/video_" + timestamp() + ".mp4";
        width = w; height = h;
        pixels.resize((size_t)w * h * 3);

        string cmd = ffmpeg +
            " -y -loglevel error -f rawvideo -pix_fmt rgb24 -s " + to_string(w) + "x" + to_string(h) +
            " -r " + to_string(FPS) + " -i - -vf \"vflip,crop=trunc(iw/2)*2:trunc(ih/2)*2\"" +
            " -c:v libx264 -preset veryfast -crf 18 -pix_fmt yuv420p \"" + path + "\"";

        pipe = _popen(("\"" + cmd + "\"").c_str(), "wb");
        if (!pipe)
        {
            cout << "Couldn't start ffmpeg. Install it with:  winget install Gyan.FFmpeg" << endl;
            return;
        }
        recording = true;
        frames = 0;
        nextFrameTime = now;
        cout << "Recording... (press V again to stop)" << endl;
    }
};

// exporting the glitchedobj 
// d = save obj
void exportGlitchedOBJ(Model& body, Shader& shader, unsigned int feedbackBuffer, const glm::mat4& mvp)
{
    glEnable(GL_RASTERIZER_DISCARD); 
    glBindBufferBase(GL_TRANSFORM_FEEDBACK_BUFFER, 0, feedbackBuffer);

    unsigned int query;               
    glGenQueries(1, &query);
    glBeginQuery(GL_TRANSFORM_FEEDBACK_PRIMITIVES_WRITTEN, query);
    glBeginTransformFeedback(GL_TRIANGLES);
    body.Draw(shader);
    glEndTransformFeedback();
    glEndQuery(GL_TRANSFORM_FEEDBACK_PRIMITIVES_WRITTEN);
    glDisable(GL_RASTERIZER_DISCARD);

    unsigned int triangles = 0;
    glGetQueryObjectuiv(query, GL_QUERY_RESULT, &triangles);
    glDeleteQueries(1, &query);

    // each vertex = gl_Position (4 floats) + gTexCoords (2 floats)
    const int FLOATS_PER_VERTEX = 6;
    vector<float> data((size_t)triangles * 3 * FLOATS_PER_VERTEX);
    glGetBufferSubData(GL_TRANSFORM_FEEDBACK_BUFFER, 0, data.size() * sizeof(float), data.data());
    glBindBufferBase(GL_TRANSFORM_FEEDBACK_BUFFER, 0, 0);

    // ---- write the files ----
    filesystem::create_directories(CAPTURE_DIR);
    string name = "glitched_" + filesystem::path(body.sourcePath).stem().string() + "_" + timestamp();
    string textureFile = body.firstTextureFile();
    if (textureFile.empty())
        textureFile = filesystem::path(body.sourcePath).replace_extension(".jpg").generic_string();
    string textureName = filesystem::path(textureFile).filename().string();

    // copy the texture next to the model (only the first time)
    string textureCopy = CAPTURE_DIR + "/" + textureName;
    if (!filesystem::exists(textureCopy) && filesystem::exists(textureFile))
        filesystem::copy_file(textureFile, textureCopy);

    // .mtl = material file, tells 3D programs which image to wrap on the model
    ofstream mtl(CAPTURE_DIR + "/" + name + ".mtl");
    mtl << "newmtl main\nKa 1.0 1.0 1.0\nKd 1.0 1.0 1.0\nKs 0.0 0.0 0.0\nd 1.0\nillum 1\n"
        << "map_Kd " << textureName << "\n";
    mtl.close();

    ofstream obj(CAPTURE_DIR + "/" + name + ".obj");
    obj << "# glitchbending export, " << triangles << " triangles\n";
    obj << "mtllib " << name << ".mtl\nusemtl main\n";

    // doubles for the inverse so tiny precision errors don't wobble the points
    glm::dmat4 toModel = glm::inverse(glm::dmat4(mvp));
    size_t vertexTotal = (size_t)triangles * 3;
    for (size_t i = 0; i < vertexTotal; i++)
    {
        const float* v = &data[i * FLOATS_PER_VERTEX];
        glm::dvec4 p = toModel * glm::dvec4(v[0], v[1], v[2], v[3]);
        p /= p.w;
        obj << "v " << p.x << " " << p.y << " " << p.z << "\n";
        // the model was loaded with FlipUVs, so flip it back for the file
        obj << "vt " << v[4] << " " << (1.0f - v[5]) << "\n";
    }
    // every triangle has its own 3 corners (they got pulled apart by the glitch)
    // obj files count from 1, not 0
    for (size_t t = 0; t < triangles; t++)
    {
        size_t a = t * 3 + 1, b = a + 1, c = a + 2;
        obj << "f " << a << "/" << a << " " << b << "/" << b << " " << c << "/" << c << "\n";
    }
    obj.close();

    cout << "Saved 3D model: " << CAPTURE_DIR << "/" << name << ".obj (" << triangles << " triangles)" << endl;
}

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <winhttp.h>
#include <thread>
#include <atomic>
#pragma comment(lib, "winhttp.lib")  

const string PULSOID_TOKEN_FILE = "pulsoid_token.txt";

class PulsoidWatch
{
public:
    enum Status { Off, Connecting, Connected, BadToken };

    void start()
    {
        string token = readToken();
        if (token.empty())
        {
            cout << "Pulsoid: no token in " << PULSOID_TOKEN_FILE << " - watch heart rate is off" << endl;
            return;
        }
        state = make_shared<Shared>();
        auto s = state;
        thread([s, token]() { run(s, token); }).detach();
    }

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
        atomic<double> lastReading{ -1000.0 };   
        atomic<int>    status{ Connecting };
    };
    shared_ptr<Shared> state;

    static double secondsNow()
    {
        return chrono::duration<double>(chrono::steady_clock::now().time_since_epoch()).count();
    }

    static string readToken()
    {
        ifstream file(PULSOID_TOKEN_FILE);
        string line;
        while (getline(file, line))
        {
            size_t a = line.find_first_not_of(" \t\r\n\"");
            size_t b = line.find_last_not_of(" \t\r\n\"");
            if (a == string::npos) continue;
            line = line.substr(a, b - a + 1);
            if (line[0] == '#' || line == "PASTE_TOKEN_HERE") continue;
            return line;
        }
        return "";
    }

    static float parseBpm(const string& msg)
    {
        size_t key = msg.find("\"bpm\"");
        if (key == string::npos) return -1.0f;
        size_t colon = msg.find(':', key);
        if (colon == string::npos) return -1.0f;
        return (float)atof(msg.c_str() + colon + 1);
    }

    static void run(shared_ptr<Shared> s, string token)
    {
        float retryWait = 2.0f;   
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
                return;  
            }
            if (result == 0) retryWait = 2.0f;  
            if (saidConnected) cout << "Pulsoid: connection lost, reconnecting..." << endl;
            saidConnected = false;
            this_thread::sleep_for(chrono::milliseconds((int)(retryWait * 1000)));
            retryWait = glm::min(retryWait * 2.0f, 30.0f);
        }
    }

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

// -------- menu screens (title screen etc) ------
// using components n drawn as rect on the window because im lazy
// .... isnt as easy to make pretty things compared to html/css/js sadge

enum class Screen { Title, Characters, Glitch };

struct MenuImage
{
    unsigned int id = 0;
    int w = 0, h = 0;   
};

MenuImage loadMenuImage(const char* path)
{
    MenuImage img;
    int channels;
    unsigned char* data = stbi_load(path, &img.w, &img.h, &channels, 4);
    if (!data)
    {
        cout << "Menu image failed to load D: " << path << endl;
        return img;
    }
    glGenTextures(1, &img.id);
    glBindTexture(GL_TEXTURE_2D, img.id);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, img.w, img.h, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
    glGenerateMipmap(GL_TEXTURE_2D);   
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    stbi_image_free(data);
    return img;
}
// smol shader for imgs meow
const char* MENU_VERT = R"(
#version 330 core
layout (location = 0) in vec2 aPos;   // corner of a 0-1 square
uniform vec4 rect;      // x, y, width, height in window pixels (0,0 = top left)
uniform vec2 screen;    // window size in pixels
out vec2 uv;
void main()
{
    vec2 px = rect.xy + aPos * rect.zw;
    // pixels -> opengl's -1..1 space (y flipped because pixels count down from the top)
    gl_Position = vec4(px.x / screen.x * 2.0 - 1.0, 1.0 - px.y / screen.y * 2.0, 0.0, 1.0);
    uv = aPos;
}
)";

const char* MENU_FRAG = R"(
#version 330 core
in vec2 uv;
out vec4 FragColor;
uniform sampler2D image;
uniform float alpha;    // 1 = solid, 0 = invisible (for fades)
uniform bool useImage;  // false = plain color rectangle (frames, glow)
uniform vec4 color;
void main()
{
    FragColor = useImage ? texture(image, uv) : color;
    FragColor.a *= alpha;
}
)";

struct MenuRenderer
{
    unsigned int program = 0, vao = 0, vbo = 0;

    void init()
    {
        auto compile = [](GLenum type, const char* src) {
            unsigned int s = glCreateShader(type);
            glShaderSource(s, 1, &src, nullptr);
            glCompileShader(s);
            int ok; glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
            if (!ok) { char log[512]; glGetShaderInfoLog(s, 512, nullptr, log); cout << "MENU SHADER ERROR: " << log << endl; }
            return s;
        };
        unsigned int v = compile(GL_VERTEX_SHADER, MENU_VERT);
        unsigned int f = compile(GL_FRAGMENT_SHADER, MENU_FRAG);
        program = glCreateProgram();
        glAttachShader(program, v);
        glAttachShader(program, f);
        glLinkProgram(program);
        glDeleteShader(v);
        glDeleteShader(f);

        // one square (2 triangles), reused for every image
        float quad[] = { 0,0,  1,0,  1,1,   0,0,  1,1,  0,1 };
        glGenVertexArrays(1, &vao);
        glGenBuffers(1, &vbo);
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, sizeof(quad), quad, GL_STATIC_DRAW);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
        glBindVertexArray(0);
    }

    // draw an image in a rectangle given in window pixels
    void draw(const MenuImage& img, float x, float y, float w, float h, float winW, float winH, float alpha = 1.0f)
    {
        glUseProgram(program);
        glUniform4f(glGetUniformLocation(program, "rect"), x, y, w, h);
        glUniform2f(glGetUniformLocation(program, "screen"), winW, winH);
        glUniform1f(glGetUniformLocation(program, "alpha"), alpha);
        glUniform1i(glGetUniformLocation(program, "useImage"), 1);
        glUniform1i(glGetUniformLocation(program, "image"), 0);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, img.id);
        glBindVertexArray(vao);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        glBindVertexArray(0);
    }

    // plain filled rectangle in one color (r, g, b, a from 0-1)
    void fill(float x, float y, float w, float h, glm::vec4 c, float winW, float winH)
    {
        glUseProgram(program);
        glUniform4f(glGetUniformLocation(program, "rect"), x, y, w, h);
        glUniform2f(glGetUniformLocation(program, "screen"), winW, winH);
        glUniform1f(glGetUniformLocation(program, "alpha"), 1.0f);
        glUniform1i(glGetUniformLocation(program, "useImage"), 0);
        glUniform4f(glGetUniformLocation(program, "color"), c.r, c.g, c.b, c.a);
        glBindVertexArray(vao);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        glBindVertexArray(0);
    }

    // just the border of a rectangle, "t" pixels thick (drawn as 4 thin filled rectangles)
    void outline(float x, float y, float w, float h, float t, glm::vec4 c, float winW, float winH)
    {
        fill(x, y, w, t, c, winW, winH);              // top
        fill(x, y + h - t, w, t, c, winW, winH);      // bottom
        fill(x, y + t, t, h - 2 * t, c, winW, winH);  // left
        fill(x + w - t, y + t, t, h - 2 * t, c, winW, winH);   // right
    }
};

// ---- tiny pixel font (5 wide x 7 tall) for the numbers + words on the glitch screen ----
// each row is 5 bits, leftmost pixel = 0b10000. only the letters the screen uses + a few spares
struct Glyph { char c; unsigned char rows[7]; };
const Glyph PIXEL_FONT[] = {
    {'0',{0b01110,0b10001,0b10011,0b10101,0b11001,0b10001,0b01110}},
    {'1',{0b00100,0b01100,0b00100,0b00100,0b00100,0b00100,0b01110}},
    {'2',{0b01110,0b10001,0b00001,0b00010,0b00100,0b01000,0b11111}},
    {'3',{0b11111,0b00010,0b00100,0b00010,0b00001,0b10001,0b01110}},
    {'4',{0b00010,0b00110,0b01010,0b10010,0b11111,0b00010,0b00010}},
    {'5',{0b11111,0b10000,0b11110,0b00001,0b00001,0b10001,0b01110}},
    {'6',{0b00110,0b01000,0b10000,0b11110,0b10001,0b10001,0b01110}},
    {'7',{0b11111,0b00001,0b00010,0b00100,0b01000,0b01000,0b01000}},
    {'8',{0b01110,0b10001,0b10001,0b01110,0b10001,0b10001,0b01110}},
    {'9',{0b01110,0b10001,0b10001,0b01111,0b00001,0b00010,0b01100}},
    {'A',{0b01110,0b10001,0b10001,0b11111,0b10001,0b10001,0b10001}},
    {'B',{0b11110,0b10001,0b10001,0b11110,0b10001,0b10001,0b11110}},
    {'C',{0b01110,0b10001,0b10000,0b10000,0b10000,0b10001,0b01110}},
    {'D',{0b11100,0b10010,0b10001,0b10001,0b10001,0b10010,0b11100}},
    {'E',{0b11111,0b10000,0b10000,0b11110,0b10000,0b10000,0b11111}},
    {'F',{0b11111,0b10000,0b10000,0b11110,0b10000,0b10000,0b10000}},
    {'G',{0b01110,0b10001,0b10000,0b10111,0b10001,0b10001,0b01111}},
    {'H',{0b10001,0b10001,0b10001,0b11111,0b10001,0b10001,0b10001}},
    {'I',{0b01110,0b00100,0b00100,0b00100,0b00100,0b00100,0b01110}},
    {'K',{0b10001,0b10010,0b10100,0b11000,0b10100,0b10010,0b10001}},
    {'L',{0b10000,0b10000,0b10000,0b10000,0b10000,0b10000,0b11111}},
    {'M',{0b10001,0b11011,0b10101,0b10101,0b10001,0b10001,0b10001}},
    {'N',{0b10001,0b10001,0b11001,0b10101,0b10011,0b10001,0b10001}},
    {'O',{0b01110,0b10001,0b10001,0b10001,0b10001,0b10001,0b01110}},
    {'P',{0b11110,0b10001,0b10001,0b11110,0b10000,0b10000,0b10000}},
    {'R',{0b11110,0b10001,0b10001,0b11110,0b10100,0b10010,0b10001}},
    {'S',{0b01111,0b10000,0b10000,0b01110,0b00001,0b00001,0b11110}},
    {'T',{0b11111,0b00100,0b00100,0b00100,0b00100,0b00100,0b00100}},
    {'U',{0b10001,0b10001,0b10001,0b10001,0b10001,0b10001,0b01110}},
    {'V',{0b10001,0b10001,0b10001,0b10001,0b10001,0b01010,0b00100}},
    {'W',{0b10001,0b10001,0b10001,0b10101,0b10101,0b10101,0b01010}},
    {'Y',{0b10001,0b10001,0b01010,0b00100,0b00100,0b00100,0b00100}},
    {'%',{0b11000,0b11001,0b00010,0b00100,0b01000,0b10011,0b00011}},
    {'-',{0b00000,0b00000,0b00000,0b11111,0b00000,0b00000,0b00000}},
    {':',{0b00000,0b01100,0b01100,0b00000,0b01100,0b01100,0b00000}},
    {'.',{0b00000,0b00000,0b00000,0b00000,0b00000,0b01100,0b01100}},
    {'?',{0b01110,0b10001,0b00001,0b00010,0b00100,0b00000,0b00100}},
};

// width of some text drawn with "px" sized pixels (each letter is 5 wide + 1 gap)
float pixelTextWidth(const string& text, float px) { return text.empty() ? 0.0f : (text.size() * 6.0f - 1.0f) * px; }

// draws text (UPPERCASE) with its top left corner at x, y (window pixels). spaces + unknown letters = blank
void drawPixelText(MenuRenderer& menu, const string& text, float x, float y, float px, glm::vec4 color, float winW, float winH)
{
    for (size_t i = 0; i < text.size(); i++)
    {
        const Glyph* g = nullptr;
        for (const Glyph& f : PIXEL_FONT) if (f.c == text[i]) { g = &f; break; }
        if (!g) continue;
        float gx = x + i * 6.0f * px;
        for (int row = 0; row < 7; row++)
        {
            // draw each run of lit pixels in a row as one rectangle (fewer draws)
            int col = 0;
            while (col < 5)
            {
                if (!(g->rows[row] & (0b10000 >> col))) { col++; continue; }
                int start = col;
                while (col < 5 && (g->rows[row] & (0b10000 >> col))) col++;
                menu.fill(gx + start * px, y + row * px, (col - start) * px, px, color, winW, winH);
            }
        }
    }
}

// the heart rate colors (same as the data website): calm = pale sky -> fast = deep grid blue
glm::vec4 bpmColor(float bpm)
{
    if (bpm < 80.0f)  return glm::vec4(189, 230, 250, 255) / 255.0f;
    if (bpm < 90.0f)  return glm::vec4(114, 209, 249, 255) / 255.0f;
    if (bpm < 100.0f) return glm::vec4(63, 162, 214, 255) / 255.0f;
    return glm::vec4(48, 90, 217, 255) / 255.0f;
}

struct Character
{
    unique_ptr<Model> model;
    glm::vec3 center;  
    float size;         
};

// design pixels -> window pixels
struct DesignSpace
{
    float scale, offX, offY;
    DesignSpace(float designW, float designH, float winW, float winH)
    {
        scale = glm::max(winW / designW, winH / designH);
        offX = (winW - designW * scale) * 0.5f;
        offY = (winH - designH * scale) * 0.5f;
    }
    float x(float dx) const { return offX + dx * scale; }
    float y(float dy) const { return offY + dy * scale; }
    float s(float d)  const { return d * scale; }
};

// ------ main int -------
int main()
{
    glfwInit();

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);

    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "glitchbending", NULL, NULL);
    if (window == NULL)
    {
        cout << "Failed to create GLFW window :(" << endl;
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetScrollCallback(window, scroll_callback);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        cout << "Failed to initialize GLAD" << endl;
        return -1;
    }

    glEnable(GL_DEPTH_TEST);

  
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // loading chars
    vector<Character> characters;
    unsigned int mostTriangles = 0;   
    for (const string& path : findCharacterOBJs())
    {
        Character c;
        c.model = make_unique<Model>(path);
        if (c.model->triangleCount == 0) continue;   
        c.center = (c.model->minBound + c.model->maxBound) * 0.5f;
      
        c.size = glm::length(c.model->maxBound - c.model->minBound);
        mostTriangles = glm::max(mostTriangles, c.model->triangleCount);
        cout << "Loaded " << path << ": " << c.model->vertexCount << " vertices, "
             << c.model->triangleCount << " triangles, " << c.model->textureCount() << " texture(s)" << endl;
        characters.push_back(move(c));
    }
    if (characters.empty())
    {
        cout << "No characters could be loaded :(" << endl;
        glfwTerminate();
        return -1;
    }

    // when char is selected & being glitched
    int selected = 0;
    Model* body = characters[0].model.get();
    glm::vec3 center = characters[0].center;
    float size = characters[0].size;

    // read shader file & compiles them
    Shader shader("shaders/glitch.vert", "shaders/glitch.frag", "shaders/glitch.geom");


    // exporting glitched model (D key)
    const char* captured[] = { "gl_Position", "gTexCoords" };
    glTransformFeedbackVaryings(shader.ID, 2, captured, GL_INTERLEAVED_ATTRIBS);
    glLinkProgram(shader.ID);

     unsigned int feedbackBuffer;
    glGenBuffers(1, &feedbackBuffer);
    glBindBuffer(GL_TRANSFORM_FEEDBACK_BUFFER, feedbackBuffer);
    glBufferData(GL_TRANSFORM_FEEDBACK_BUFFER, (size_t)mostTriangles * 3 * 6 * sizeof(float), NULL, GL_DYNAMIC_READ);
    glBindBuffer(GL_TRANSFORM_FEEDBACK_BUFFER, 0);


 
    float bpm = 0.0f;   
    PulsoidWatch watch;
    watch.start();   // reads pulsoid_token.txt + connects to the watch (without this the heart rate never comes in)
    int lastSource = -1;

    // counting each beat -> to know which beatphase we are in
    float beatPhase = 0.0f;


    //-------glitch progression -----
    // 0.0 = clean ; 1.0 = fully glitches
    // rate for distortion intensity 
    // normal & below = no change
    // above normal = * 0.25

    float glitch = 0.0f;
    const float stateRate[] = { 0.0f, 0.0f, 0.25f };

    const float rampSeconds = 60.0f;
    
    // me when im fuckass cpp and random func doesnt exist
    random_device rd;
    float colorSeed = (float)(rd() % 1000) / 10.0f;   
    

    int lastShownBpm = -1;     
    int lastShownGlitch = -1;
    bool lastShownRecording = false;
    VideoRecorder recorder;

    float lastTime = (float)glfwGetTime();

    // ---- mouse camera state ----
    double lastMouseX, lastMouseY;
    glfwGetCursorPos(window, &lastMouseX, &lastMouseY);
    bool autoSpin = true;     
    float spinAngle = 0.0f;   

    // ---- menu screens :3 (making it pretty) ----
    Screen screen = Screen::Title; 
    MenuRenderer menu;
    menu.init();
    // starting screen images
    MenuImage titleBackground = loadMenuImage("menu_icons/starting_screen/background.png");
    MenuImage titleText       = loadMenuImage("menu_icons/starting_screen/title.png");
    MenuImage titleStart      = loadMenuImage("menu_icons/starting_screen/start button.png");
    // character screen images
    MenuImage charBackground  = loadMenuImage("menu_icons/character_screen/window size.png");
    MenuImage cardSelected    = loadMenuImage("menu_icons/character_screen/selected_box.png");          // from selected box.svg
    MenuImage cardLeft        = loadMenuImage("menu_icons/character_screen/left_notselected_char.png"); // from the .svg
    MenuImage cardRight       = loadMenuImage("menu_icons/character_screen/right_notselected_char.png");
    MenuImage charTitle       = loadMenuImage("menu_icons/character_screen/choose_char_title.png");
    MenuImage charStart       = loadMenuImage("menu_icons/character_screen/2pg_start button.png");
    MenuImage leftArrow       = loadMenuImage("menu_icons/character_screen/left_next_notclicked.png");
    MenuImage leftArrowOn     = loadMenuImage("menu_icons/character_screen/left_next_clicked.png");
    MenuImage rightArrow      = loadMenuImage("menu_icons/character_screen/right_next_notclicked.png");
    MenuImage rightArrowOn    = loadMenuImage("menu_icons/character_screen/right_next_clicked.png");
    // glitch screen images
    MenuImage glitchBackground = loadMenuImage("menu_icons/glitch_screen/background.png");
    MenuImage viewerFrame      = loadMenuImage("menu_icons/glitch_screen/model_viewer.png");   // from model_viewer.svg
    MenuImage statsFrame       = loadMenuImage("menu_icons/glitch_screen/stats_bar.png");
    MenuImage timelineFrame    = loadMenuImage("menu_icons/glitch_screen/timeline_bar.png");   // from timeline_bar.svg
    MenuImage homeButton       = loadMenuImage("menu_icons/glitch_screen/back_to_home_button.png");

    const float DESIGN_W = 1920.0f, DESIGN_H = 1080.0f;
    const glm::vec2 TITLE_START_CENTER = glm::vec2(960.0f, 790.0f);   


    // -------- character screen ------------------
    const glm::vec2 CHAR_TITLE_POS     = glm::vec2(388.0f, 12.0f);    
    // the white inside of each card, where the character spins (x, y, width, height)
    // left / middle (selected) / right. the side cards are a bit smaller than the selected one
    const glm::vec4 CARD_INSIDE[3] = { glm::vec4(177.5f, 262.5f, 422.0f, 624.0f),
                                       glm::vec4(735.0f, 242.0f, 449.0f, 664.0f),
                                       glm::vec4(1320.5f, 262.5f, 422.0f, 624.0f) };
    // how far in from the card image's corner its white inside starts (the corner squares + pink glow stick out)
    const float SIDE_CARD_INSET = 16.77f, SELECTED_CARD_INSET = 54.94f;
    const glm::vec2 LEFT_ARROW_POS     = glm::vec2(768.0f, 968.0f);
    const glm::vec2 RIGHT_ARROW_POS    = glm::vec2(1070.0f, 968.0f);
    const glm::vec2 CHAR_START_CENTER  = glm::vec2(961.0f, 996.0f);

    // -------- glitch screen (top left corners, measured from model_viewer_screen.png) ----------
    const glm::vec2 VIEWER_POS         = glm::vec2(333.0f, 165.0f);   // model_viewer.png, 10px blue frame
    const float VIEWER_BORDER          = 10.0f;
    const glm::vec2 STATS_POS          = glm::vec2(156.0f, 232.0f);   // stats_bar.png, 5px frame
    const glm::vec2 TIMELINE_POS       = glm::vec2(396.0f, 868.0f);   // timeline_bar.png, 5px frame
    const float BAR_BORDER             = 5.0f;
    const glm::vec2 HOME_BUTTON_POS    = glm::vec2(1583.0f, 889.0f);
    const float HOME_BUTTON_SCALE      = 1.0f;   // 1.0 = the image's own size (337 x 188)
    // heart rate timeline: one bar per second, newest on the right
    const int TIMELINE_BARS            = 140;
    vector<float> bpmHistory;          // -1 = the watch wasn't sending that second (drawn as a gap)
    float historyTimer = 0.0f;

    float titleStartHover = 0.0f;    
    float charStartHover = 0.0f;
    float homeHover = 0.0f;
    bool pressedOnHome = false;      
    float previewSpin = 0.0f;        
    bool mouseWasDown = false;
    GLFWcursor* handCursor = glfwCreateStandardCursor(GLFW_HAND_CURSOR);

    while (!glfwWindowShouldClose(window))
    {

        // ---- time ----
        float now = (float)glfwGetTime();
        float dt = now - lastTime;
        lastTime = now;

        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
            glfwSetWindowShouldClose(window, true);
        if (keyPressed(window, GLFW_KEY_F11)) toggleFullscreen(window);

        // ----------  menu scren (glitch & chars) ----------
        if (screen != Screen::Glitch)
        {
            int winW, winH;
            glfwGetWindowSize(window, &winW, &winH);
            if (winW == 0 || winH == 0) { glfwPollEvents(); continue; }   
            float W = (float)winW, H = (float)winH;
            DesignSpace ds(DESIGN_W, DESIGN_H, W, H);

            // ---- mouse ----
          
            double mx, my;
            glfwGetCursorPos(window, &mx, &my);
            bool mouseDown = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
            bool released = mouseWasDown && !mouseDown;
            mouseWasDown = mouseDown;
            auto over = [&](float x, float y, float w, float h) {
                return mx > x && mx < x + w && my > y && my < y + h;
            };
            float ease = glm::min(dt * 12.0f, 1.0f);  
            bool wantHand = false;                   

            glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
            glDisable(GL_DEPTH_TEST); 

            // ---------- title screen  ----------
            if (screen == Screen::Title)
            {
                float bw = ds.s((float)titleStart.w) * (1.0f + 0.06f * titleStartHover);
                float bh = ds.s((float)titleStart.h) * (1.0f + 0.06f * titleStartHover);
                float bx = ds.x(TITLE_START_CENTER.x) - bw * 0.5f;
                float by = ds.y(TITLE_START_CENTER.y) - bh * 0.5f;
                bool overStart = over(bx, by, bw, bh);
                titleStartHover += ((overStart ? 1.0f : 0.0f) - titleStartHover) * ease;
                wantHand = overStart;

                menu.draw(titleBackground, ds.x(0), ds.y(0), ds.s(DESIGN_W), ds.s(DESIGN_H), W, H);
                menu.draw(titleText, ds.x(0), ds.y(0), ds.s(DESIGN_W), ds.s(DESIGN_H), W, H);
                menu.draw(titleStart, bx, by, bw, bh, W, H);

                if ((released && overStart) || keyPressed(window, GLFW_KEY_ENTER))
                    screen = Screen::Characters;
            }
            // ---------- character selection screen ----------
     
            else
            {
                int n = (int)characters.size();
                auto wrap = [&](int i) { return ((i % n) + n) % n; };   

               
                int slot[3] = { n >= 3 ? wrap(selected - 1) : -1,
                                selected,
                                n >= 2 ? wrap(selected + 1) : -1 };

                // each card's inside in window pixels
                float cx[3], cy[3], cw[3], ch[3];
                for (int i = 0; i < 3; i++)
                {
                    cx[i] = ds.x(CARD_INSIDE[i].x); cy[i] = ds.y(CARD_INSIDE[i].y);
                    cw[i] = ds.s(CARD_INSIDE[i].z); ch[i] = ds.s(CARD_INSIDE[i].w);
                }

                // buttons
                float aw = ds.s((float)leftArrow.w), ah = ds.s((float)leftArrow.h);
                float lx = ds.x(LEFT_ARROW_POS.x),  ly = ds.y(LEFT_ARROW_POS.y);
                float rx = ds.x(RIGHT_ARROW_POS.x), ry = ds.y(RIGHT_ARROW_POS.y);
                float sw = ds.s((float)charStart.w) * (1.0f + 0.06f * charStartHover);
                float sh = ds.s((float)charStart.h) * (1.0f + 0.06f * charStartHover);
                float sx = ds.x(CHAR_START_CENTER.x) - sw * 0.5f;
                float sy = ds.y(CHAR_START_CENTER.y) - sh * 0.5f;

                bool overLeft  = over(lx, ly, aw, ah);
                bool overRight = over(rx, ry, aw, ah);
                bool overStart = over(sx, sy, sw, sh);
                bool overLeftCard  = slot[0] >= 0 && over(cx[0], cy[0], cw[0], ch[0]);
                bool overRightCard = slot[2] >= 0 && over(cx[2], cy[2], cw[2], ch[2]);
                charStartHover += ((overStart ? 1.0f : 0.0f) - charStartHover) * ease;
                wantHand = overLeft || overRight || overStart || overLeftCard || overRightCard;

                // ---- flip thru characters ----
                if ((released && (overLeft || overLeftCard)) || keyPressed(window, GLFW_KEY_LEFT))
                    selected = wrap(selected - 1);
                if ((released && (overRight || overRightCard)) || keyPressed(window, GLFW_KEY_RIGHT))
                    selected = wrap(selected + 1);
                // refresh the cards in case the selection just changed
                slot[0] = n >= 3 ? wrap(selected - 1) : -1;
                slot[1] = selected;
                slot[2] = n >= 2 ? wrap(selected + 1) : -1;

            // bg & other ui shit
                menu.draw(charBackground, ds.x(0), ds.y(0), ds.s(DESIGN_W), ds.s(DESIGN_H), W, H);
                menu.draw(charTitle, ds.x(CHAR_TITLE_POS.x), ds.y(CHAR_TITLE_POS.y),
                          ds.s((float)charTitle.w), ds.s((float)charTitle.h), W, H);
                // card boxes: side cards (blue, crossed out) + the selected one (pink with its glow)
                // (an empty side spot, when there are only 1-2 characters, just shows the background)
                const MenuImage* cardImg[3] = { &cardLeft, &cardSelected, &cardRight };
                for (int i = 0; i < 3; i++)
                {
                    if (slot[i] < 0) continue;
                    float inset = ds.s(i == 1 ? SELECTED_CARD_INSET : SIDE_CARD_INSET);
                    menu.draw(*cardImg[i], cx[i] - inset, cy[i] - inset,
                              ds.s((float)cardImg[i]->w), ds.s((float)cardImg[i]->h), W, H);
                }


                // char spinning in there card (no glitch)
                previewSpin += dt * 0.6f;
                int fbW, fbH;
                glfwGetFramebufferSize(window, &fbW, &fbH);
                float toFbX = fbW / W, toFbY = fbH / H;  
                glEnable(GL_DEPTH_TEST);
                glClear(GL_DEPTH_BUFFER_BIT);
                for (int i = 0; i < 3; i++)
                {
                    if (slot[i] < 0) continue;
                    Character& c = characters[slot[i]];
                    glViewport((int)(cx[i] * toFbX), (int)(fbH - (cy[i] + ch[i]) * toFbY),
                               (int)(cw[i] * toFbX), (int)(ch[i] * toFbY));

                    glm::mat4 cardProj = glm::perspective(glm::radians(45.0f), cw[i] / ch[i], 0.01f, c.size * 10.0f);
                    glm::mat4 cardView = glm::lookAt(glm::vec3(0.0f, 0.0f, c.size * 1.1f),
                                                     glm::vec3(0.0f), glm::vec3(0.0f, 1.0f, 0.0f));
                    glm::mat4 cardModel = glm::rotate(glm::mat4(1.0f), previewSpin, glm::vec3(0.0f, 1.0f, 0.0f));
                    cardModel = glm::translate(cardModel, -c.center);

                    shader.use();
                    shader.setMat4("projection", cardProj);
                    shader.setMat4("view", cardView);
                    shader.setMat4("model", cardModel);
                    shader.setFloat("time", now);
                    shader.setFloat("bpm", 70.0f);
                    shader.setInt("bpmState", 1);
                    shader.setFloat("beatPhase", 0.0f);
                    shader.setFloat("deleteAmount", 0.0f);
                    shader.setFloat("glitch", 0.0f);
                    shader.setFloat("seed", colorSeed);
                    shader.setFloat("modelSize", c.size);
                    shader.setVec3("modelCenter", c.center);
                    c.model->Draw(shader);
                }
                glViewport(0, 0, fbW, fbH);   
                glDisable(GL_DEPTH_TEST);

                menu.draw(overLeft  ? leftArrowOn  : leftArrow,  lx, ly, aw, ah, W, H);
                menu.draw(overRight ? rightArrowOn : rightArrow, rx, ry, aw, ah, W, H);
                menu.draw(charStart, sx, sy, sw, sh, W, H);

                if ((released && overStart) || keyPressed(window, GLFW_KEY_ENTER))
                {
                    Character& c = characters[selected];
                    body = c.model.get();
                    center = c.center;
                    size = c.size;
                    screen = Screen::Glitch;
                    glitch = 0.0f;
                    spinAngle = 0.0f;
                    camFar = 0.0f; camPitch = 0.0f; camZoom = 1.0f; camPan = glm::vec3(0.0f);
                    wantHand = false;
                    glfwGetCursorPos(window, &lastMouseX, &lastMouseY);  
                    lastShownBpm = -1;
                    bpmHistory.clear();   // fresh heart rate timeline for each person
                    historyTimer = 0.0f;
                    cout << "Glitching: " << body->sourcePath << endl;
                }
                else if (keyPressed(window, GLFW_KEY_BACKSPACE))
                    screen = Screen::Title;
            }

            glEnable(GL_DEPTH_TEST);
            glfwSetCursor(window, wantHand ? handCursor : NULL);  
            glfwSwapBuffers(window);
            glfwPollEvents();
            continue;  
        }

        // ------------- glitch screen!!! -------
        if (keyPressed(window, GLFW_KEY_BACKSPACE))
        {
            screen = Screen::Characters;
            glfwSetWindowTitle(window, "glitchbending");
            glfwSwapBuffers(window);
            glfwPollEvents();
            continue;
        }

        // go back to home button

        int winW, winH;
        glfwGetWindowSize(window, &winW, &winH);
        winW = glm::max(winW, 1); winH = glm::max(winH, 1);
        DesignSpace homeDs(DESIGN_W, DESIGN_H, (float)winW, (float)winH);

        float homeW = homeDs.s(homeButton.w * HOME_BUTTON_SCALE) * (1.0f + 0.06f * homeHover);
        float homeH = homeDs.s(homeButton.h * HOME_BUTTON_SCALE) * (1.0f + 0.06f * homeHover);
        float homeX = homeDs.x(HOME_BUTTON_POS.x + homeButton.w * HOME_BUTTON_SCALE * 0.5f) - homeW * 0.5f;
        float homeY = homeDs.y(HOME_BUTTON_POS.y + homeButton.h * HOME_BUTTON_SCALE * 0.5f) - homeH * 0.5f;
        double homeMx, homeMy;
        glfwGetCursorPos(window, &homeMx, &homeMy);
        bool overHome = homeMx > homeX + homeW * (21.0f / 337.0f) && homeMx < homeX + homeW * (316.0f / 337.0f)
                     && homeMy > homeY + homeH * (35.0f / 188.0f) && homeMy < homeY + homeH * (153.0f / 188.0f);
        homeHover += ((overHome ? 1.0f : 0.0f) - homeHover) * glm::min(dt * 12.0f, 1.0f);

        bool homeMouseDown = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
        if (homeMouseDown && !mouseWasDown) pressedOnHome = overHome;   // where the click started
        bool homeClicked = mouseWasDown && !homeMouseDown && pressedOnHome && overHome;
        if (!homeMouseDown) pressedOnHome = false;
        mouseWasDown = homeMouseDown;

        if (homeClicked)
        {
            screen = Screen::Title;
            homeHover = 0.0f;
            glfwSetWindowTitle(window, "glitchbending");
            glfwSetCursor(window, NULL);
            glfwSwapBuffers(window);
            glfwPollEvents();
            continue;
        }

        // ------ visual ui for glitch screen)

        // ---- heart rate ----
        // the watch (pulsoid) drives the bpm. if it stops sending (no internet, watch off,
        // lost your pulse) the bpm FREEZES at the last reading and the title shows a WATCH ERROR.
        bool fromWatch = watch.fresh();
        if (fromWatch)
        {
            // glide towards the new reading instead of jumping (the watch updates about once a second)
            bpm += (watch.bpm() - bpm) * glm::min(dt * 1.5f, 1.0f);
        }
        // else: watch problem -> leave bpm exactly where it was (holds the last reading)
        bpm = glm::clamp(bpm, 40.0f, 180.0f);   // keep it in a believable human range

        // which state that bpm is in: 0 = low, 1 = normal, 2 = high
        int bpmState = (bpm < 60.0f) ? 0 : (bpm <= 90.0f ? 1 : 2);

        // advance the heartbeat counter by (beats per second * seconds this frame)
        beatPhase += (bpm / 60.0f) * dt;

        // build up the glitch over time, faster at higher heart rates
        glitch += stateRate[bpmState] * dt / rampSeconds;
        // R = reset back to a clean body (handy for testing)
        if (glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS) glitch = 0.0f;
        glitch = glm::clamp(glitch, 0.0f, 1.0f);

        // heart rate timeline: remember one reading per second (-1 = the watch wasn't sending)
        historyTimer += dt;
        while (historyTimer >= 1.0f)
        {
            historyTimer -= 1.0f;
            bpmHistory.push_back(fromWatch ? bpm : -1.0f);
            if ((int)bpmHistory.size() > TIMELINE_BARS) bpmHistory.erase(bpmHistory.begin());
        }

        // show the current bpm + glitch progress in the window title
        int glitchPercent = (int)(glitch * 100.0f);
        // where the bpm is coming from:
        //   0 = ERROR not connected to pulsoid   1 = ERROR connected but the watch isn't sending
        //   2 = live watch
        bool watchOnline = watch.status() == PulsoidWatch::Connected;
        int source = fromWatch ? 2 : (watchOnline ? 1 : 0);
        if (source != lastSource && source <= 1)
            cout << (source == 0 ? "WATCH ERROR: not connected to Pulsoid - check the internet + pulsoid_token.txt"
                                 : "WATCH ERROR: no heart rate - check the watch is on your wrist + the Pulsoid app is running")
                 << " (holding " << (int)bpm << " bpm)" << endl;
        if (source != lastSource && source == 2)
            cout << "Watch heart rate is live" << endl;
        if ((int)bpm != lastShownBpm || glitchPercent != lastShownGlitch || source != lastSource
            || recorder.recording != lastShownRecording)
        {
            lastShownBpm = (int)bpm;
            lastShownGlitch = glitchPercent;
            lastSource = source;
            lastShownRecording = recorder.recording;
            const char* stateName[] = { "LOW", "NORMAL", "HIGH" };
            const char* sourceName[] = { "WATCH ERROR: not connected to Pulsoid (holding last bpm)",
                                         "WATCH ERROR: watch not sending (holding last bpm)",
                                         "watch" };
            string title = "glitchbending | " + to_string(lastShownBpm) + " bpm (" + stateName[bpmState] + ")"
                         + " | glitch " + to_string(glitchPercent) + "% | " + sourceName[source]
                         + (recorder.recording ? "  |  [REC]" : "");
            glfwSetWindowTitle(window, title.c_str());
        }

      
        glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        int w, h;
        glfwGetFramebufferSize(window, &w, &h);
        if (h == 0) h = 1;

        // ---- glitch screen ui, behind the model: background grid + the model viewer frame ----
        float W = (float)winW, H = (float)winH;
        DesignSpace& ds = homeDs;
        glDisable(GL_DEPTH_TEST);
        menu.draw(glitchBackground, ds.x(0), ds.y(0), ds.s(DESIGN_W), ds.s(DESIGN_H), W, H);
        menu.draw(viewerFrame, ds.x(VIEWER_POS.x), ds.y(VIEWER_POS.y),
                  ds.s((float)viewerFrame.w), ds.s((float)viewerFrame.h), W, H);
        glEnable(GL_DEPTH_TEST);

        // the model only draws inside the viewer's white area
        float vx = ds.x(VIEWER_POS.x + VIEWER_BORDER), vy = ds.y(VIEWER_POS.y + VIEWER_BORDER);
        float vw = ds.s(viewerFrame.w - 2 * VIEWER_BORDER), vh = ds.s(viewerFrame.h - 2 * VIEWER_BORDER);
        float toFbX = w / W, toFbY = h / H;   // window pixels -> framebuffer pixels (differs on high-dpi screens)
        glViewport((int)(vx * toFbX), (int)(h - (vy + vh) * toFbY), (int)(vw * toFbX), (int)(vh * toFbY));

        glm::mat4 projection = glm::perspective(glm::radians(45.0f),
                                                vw / glm::max(vh, 1.0f),
                                                0.01f, size * 10.0f);

        // mouse controls :333333
        // c = reset camera pos ; space = autospin t/f
        double mouseX, mouseY;
        glfwGetCursorPos(window, &mouseX, &mouseY);
        float dx = (float)(mouseX - lastMouseX);
        float dy = (float)(mouseY - lastMouseY);
        lastMouseX = mouseX;
        lastMouseY = mouseY;

        if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS && !pressedOnHome)
        {
            camFar   -= dx * 0.005f;
            camPitch += dy * 0.005f;
            camPitch = glm::clamp(camPitch, -1.5f, 1.5f);
        }

        float camDist = size * 1.2f * camZoom;
        glm::vec3 camDir = glm::vec3(cos(camPitch) * sin(camFar),
                                     sin(camPitch),
                                     cos(camPitch) * cos(camFar));
        glm::vec3 camRight = glm::normalize(glm::cross(glm::vec3(0.0f, 1.0f, 0.0f), camDir));
        glm::vec3 camUp    = glm::cross(camDir, camRight);

        if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS)
        {
            float panSpeed = camDist * 0.001f;
            camPan += (-dx * camRight + dy * camUp) * panSpeed;
        }

        if (glfwGetKey(window, GLFW_KEY_C) == GLFW_PRESS)
        {
            camFar = 0.0f; camPitch = 0.0f; camZoom = 1.0f; camPan = glm::vec3(0.0f);
        }

        if (keyPressed(window, GLFW_KEY_SPACE)) autoSpin = !autoSpin;

        // where the camera is located
        glm::mat4 view = glm::lookAt(camPan + camDir * camDist,
                                     camPan,
                                     camUp);

        // rotating the model in the center

        if (autoSpin) spinAngle += dt * 0.5f;
        glm::mat4 model = glm::mat4(1.0f);   
        model = glm::rotate(model, spinAngle, glm::vec3(0.0f, 1.0f, 0.0f));
        model = glm::translate(model, -center);

        // ---- glitch shader uniforms ----
        // faces only start disappearing once the glitch is past 30%

        const float maxDelete = 0.15f;   
        float deleteAmount = glm::clamp((glitch - 0.3f) / 0.7f, 0.0f, 1.0f) * maxDelete;

     
        // runs current shader program 
        // sets the uniform var in the shader program 

        shader.use();
        shader.setMat4("projection", projection);
        shader.setMat4("view", view);
        shader.setMat4("model", model);
        shader.setFloat("time", now);
        shader.setFloat("bpm", bpm);
        shader.setInt("bpmState", bpmState);
        shader.setFloat("beatPhase", beatPhase);
        shader.setFloat("deleteAmount", deleteAmount);
        shader.setFloat("glitch", glitch);
        shader.setFloat("seed", colorSeed);
        shader.setFloat("modelSize", size);   
        shader.setVec3("modelCenter", center); 

        body->Draw(shader);
        glViewport(0, 0, w, h);   // back to the whole window for the ui

        // D = glitched 3D model (.obj) -> saved in the "captures" folder
        if (keyPressed(window, GLFW_KEY_D)) exportGlitchedOBJ(*body, shader, feedbackBuffer, projection * view * model);

        // ---- glitch screen ui, in front of the model ----
        glDisable(GL_DEPTH_TEST);
        const glm::vec4 UI_BLUE = glm::vec4(48, 90, 217, 255) / 255.0f;   // #305AD9, same as the frames
        const glm::vec4 UI_PINK = glm::vec4(228, 0, 120, 255) / 255.0f;   // #e40078

        // stats box: big bpm, then the state + glitch amount (or a watch warning)
        menu.draw(statsFrame, ds.x(STATS_POS.x), ds.y(STATS_POS.y),
                  ds.s((float)statsFrame.w), ds.s((float)statsFrame.h), W, H);
        {
            float sx = ds.x(STATS_POS.x + BAR_BORDER + 18.0f), sy = ds.y(STATS_POS.y + BAR_BORDER + 12.0f);
            float big = ds.s(7.0f), small = ds.s(2.6f);
            string number = to_string((int)bpm);
            drawPixelText(menu, number, sx, sy, big, UI_BLUE, W, H);
            drawPixelText(menu, "BPM", sx + pixelTextWidth(number, big) + ds.s(12.0f), sy + 7 * big - 7 * ds.s(4.0f),
                          ds.s(4.0f), UI_BLUE, W, H);
            float line2 = sy + 7 * big + ds.s(11.0f);
            if (source == 2)
            {
                const char* stateWord[] = { "LOW", "NORMAL", "HIGH" };
                string state = stateWord[bpmState];
                drawPixelText(menu, state, sx, line2, small, bpmState == 2 ? UI_PINK : UI_BLUE, W, H);
                drawPixelText(menu, "GLITCH " + to_string(glitchPercent) + "%",
                              sx + pixelTextWidth("NORMAL", small) + ds.s(16.0f), line2, small, UI_BLUE, W, H);
            }
            else if (fmod(now, 1.0f) < 0.6f)   // blinks so it gets noticed
                drawPixelText(menu, source == 0 ? "NO PULSOID - HOLDING" : "NO WATCH - HOLDING", sx, line2, small, UI_PINK, W, H);
        }

        // timeline: the heart rate over the last couple of minutes, mirrored around the middle
        // (like a sound wave), newest on the right with a pink "now" line. pink bar along the bottom = glitch amount
        menu.draw(timelineFrame, ds.x(TIMELINE_POS.x), ds.y(TIMELINE_POS.y),
                  ds.s((float)timelineFrame.w), ds.s((float)timelineFrame.h), W, H);
        {
            float pad = 12.0f;
            float tx = TIMELINE_POS.x + BAR_BORDER + pad, ty = TIMELINE_POS.y + BAR_BORDER;
            float tw = timelineFrame.w - 2 * (BAR_BORDER + pad), th = timelineFrame.h - 2 * BAR_BORDER;
            float mid = ty + th * 0.5f, maxHalf = th * 0.5f - 12.0f;
            float pitch = tw / TIMELINE_BARS, barW = pitch * 0.7f;
            menu.fill(ds.x(tx), ds.y(mid) - ds.s(0.75f), ds.s(tw), ds.s(1.5f), glm::vec4(UI_BLUE.r, UI_BLUE.g, UI_BLUE.b, 0.3f), W, H);
            int count = (int)bpmHistory.size();
            for (int i = 0; i < count; i++)
            {
                float b = bpmHistory[i];
                if (b < 0.0f) continue;   // watch gap
                float half = glm::clamp((b - 50.0f) / 80.0f, 0.06f, 1.0f) * maxHalf;   // 50 bpm = flat, 130+ = full height
                float bx = tx + tw - (count - i) * pitch;   // newest bar ends at the right edge
                menu.fill(ds.x(bx), ds.y(mid - half), ds.s(barW), ds.s(2 * half), bpmColor(b), W, H);
            }
            if (count > 0)
            {
                float nowX = tx + tw - pitch + barW * 0.5f;
                menu.fill(ds.x(nowX) - ds.s(1.0f), ds.y(ty + 4.0f), ds.s(2.0f), ds.s(th - 8.0f), UI_PINK, W, H);
            }
            menu.fill(ds.x(tx), ds.y(ty + th - 5.0f), ds.s(tw * glitch), ds.s(3.0f), UI_PINK, W, H);
        }
        glEnable(GL_DEPTH_TEST);

        // S = screenshot (.jpg) -> "captures" folder ; V = start / stop recording a video (.mp4)
        // (taken before the back button is drawn, so the button isn't in them)
        if (keyPressed(window, GLFW_KEY_S)) saveScreenshot(w, h);
        if (keyPressed(window, GLFW_KEY_V)) recorder.toggle(w, h, now);
        recorder.capture(w, h, now);

        // back button on top
        glDisable(GL_DEPTH_TEST);
        menu.draw(homeButton, homeX, homeY, homeW, homeH, W, H);
        glEnable(GL_DEPTH_TEST);
        glfwSetCursor(window, overHome ? handCursor : NULL);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    recorder.stop();   
    glfwTerminate();
    return 0;
}



