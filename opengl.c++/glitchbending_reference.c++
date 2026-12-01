// =====================================================================
//  glitchbending_reference.c++
//  REFERENCE for rewriting glitchbending_opengl.c++ yourself.
//  Covers program steps 1-3:
//     STEP 1  open a window + load OpenGL functions (GLFW + glad)
//     STEP 2  load test_body.obj with Assimp (Model / processNode / processMesh)
//     STEP 3  upload the mesh + texture to the GPU (Mesh::setupMesh, TextureFromFile)
//  Nothing is DRAWN yet - that needs shaders (next steps).
//  When you run it you should see an empty dark window, and the terminal
//  prints how many meshes / vertices / triangles / textures were loaded.
//
//  Run:  .\run.bat glitchbending_reference.c++
// =====================================================================


// ---------------------------------------------------------------------
// LIBRARIES
// ---------------------------------------------------------------------
// glad MUST be included before GLFW. glad defines all the OpenGL
// functions/types; GLFW checks whether they already exist, and if GLFW
// comes first it pulls in the old system OpenGL header and they clash.
#include <glad/glad.h>
#include <GLFW/glfw3.h>

// glm = math for graphics (vec2, vec3, mat4...). It mirrors GLSL's types,
// so the data you build in C++ matches what the shaders expect.
#include <glm/glm.hpp>

// stb_image is a "single header library": the header holds BOTH the
// declarations and the code. The code is only switched on when this
// #define comes first. Do it in exactly ONE .c++ file, otherwise the
// linker sees the functions twice ("already defined" error).
#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

// Assimp reads model files (.obj, .fbx, ...) into one common structure,
// so your code doesn't need to know anything about the .obj format.
#include <assimp/Importer.hpp>     // Assimp::Importer - does the reading
#include <assimp/scene.h>          // aiScene, aiNode, aiMesh - the result
#include <assimp/postprocess.h>    // aiProcess_* flags

#include <vector>
#include <string>
#include <iostream>
#include <cstddef>                 // offsetof (used in setupMesh)
using namespace std;


// window size in pixels
const unsigned int SCR_WIDTH  = 800;
const unsigned int SCR_HEIGHT = 600;


// =====================================================================
//  DATA STRUCTS
// =====================================================================

// One point of the model.
// WHY a struct: C++ stores the fields one after another in memory:
//   [Position x y z][Normal x y z][TexCoords u v] [next vertex...]
// So a vector<Vertex> is one continuous block of floats that can be
// copied to the GPU in a single call, and we can tell OpenGL exactly
// where each field starts (see setupMesh).
struct Vertex {
    glm::vec3 Position;    // where the point is
    glm::vec3 Normal;      // which way the surface faces (needed for explode)
    glm::vec2 TexCoords;   // which spot of the image this point shows
};                         // <- structs and classes need ; after the }

// One image loaded onto the GPU.
struct Texture {
    unsigned int id;       // OpenGL's handle (a number) for the image on the GPU
    string type;           // "texture_diffuse" (color) or "texture_specular" (shine)
    string path;           // file name, used to avoid loading the same image twice
};


// =====================================================================
//  STEP 3a: TEXTURE UPLOAD
//  (Defined before Model because Model calls it. In C++ a function must
//   be declared before it's used.)
// =====================================================================

// Loads an image file and copies its pixels to the GPU.
// Returns the OpenGL id of the texture.
unsigned int TextureFromFile(const char *path, const string &directory)
{
    // The .mtl only says "test_body.jpg", so join it with the model's folder.
    string filename = directory + '/' + string(path);

    // Ask OpenGL for a new, empty texture id.
    unsigned int textureID;
    glGenTextures(1, &textureID);

    // stb_image decodes the jpg into raw pixels in normal (CPU) memory.
    // nrComponents = colour channels: 1 = gray, 3 = RGB, 4 = RGBA.
    int width, height, nrComponents;
    unsigned char *data = stbi_load(filename.c_str(), &width, &height, &nrComponents, 0);

    if (data)
    {
        // tell OpenGL how the pixels are laid out
        GLenum format = GL_RGB;
        if (nrComponents == 1) format = GL_RED;
        else if (nrComponents == 4) format = GL_RGBA;

        // "bind" = select this texture; the next texture calls apply to it.
        // OpenGL works like this everywhere: bind something, then configure it.
        glBindTexture(GL_TEXTURE_2D, textureID);

        // OpenGL assumes each row of pixels starts on a 4-byte boundary.
        // RGB rows often don't, which makes the image look skewed. 1 = no assumption.
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

        // THE UPLOAD: copies the pixels from CPU memory to GPU memory.
        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);

        // mipmaps = pre-shrunk copies (1/2, 1/4, ...). Used when the model is
        // small on screen, so the texture doesn't flicker/sparkle.
        glGenerateMipmap(GL_TEXTURE_2D);

        // what to do past the edge of the image: repeat it
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        // how to blend pixels when shrinking (uses mipmaps) / enlarging
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    }
    else
    {
        cout << "Texture failed to load: " << filename << endl;
    }

    // The GPU has its own copy now, so free the CPU copy.
    stbi_image_free(data);
    return textureID;
}


// =====================================================================
//  STEP 3b: MESH - one drawable piece of the model, stored on the GPU
// =====================================================================
class Mesh {
public:
    vector<Vertex>       vertices;   // every point
    vector<unsigned int> indices;    // every 3 numbers = one triangle (which vertices to connect)
    vector<Texture>      textures;   // images used by this piece

    // WHY indices: neighbouring triangles share corners. Storing each corner
    // once and referring to it by number saves memory.
    // NOTE for your scan: the .obj has 2,940 points, but Assimp's OBJ loader
    // makes a separate vertex for EVERY triangle corner (5,752 x 3 = 17,256),
    // so nothing is shared yet. Adding aiProcess_JoinIdenticalVertices to the
    // flags in loadModel merges the duplicates. Either way works for the
    // explode effect, because the geometry shader works per triangle.

    Mesh(vector<Vertex> vertices, vector<unsigned int> indices, vector<Texture> textures)
    {
        this->vertices = vertices;
        this->indices  = indices;
        this->textures = textures;
        setupMesh();   // upload right away, so the mesh is ready to draw
    }

    // Draw(Shader &shader) goes here later - it needs shaders.

private:
    // GPU handles (just numbers OpenGL gives us):
    //   VBO = Vertex Buffer Object   -> the vertex data on the GPU
    //   EBO = Element Buffer Object  -> the index list on the GPU
    //   VAO = Vertex Array Object    -> remembers HOW to read the VBO,
    //         so drawing later is just glBindVertexArray(VAO)
    unsigned int VAO, VBO, EBO;

    void setupMesh()
    {
        // 1. ask OpenGL for ids
        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &VBO);
        glGenBuffers(1, &EBO);

        // 2. bind the VAO FIRST - every setting below gets recorded into it
        glBindVertexArray(VAO);

        // 3. THE UPLOAD of the vertices: copy the whole vector to the GPU.
        //    size in bytes = number of vertices * bytes per vertex
        //    GL_STATIC_DRAW = "uploaded once, drawn many times" (a hint for speed).
        //    The explode effect happens in the geometry shader, so this data
        //    never has to change - that's why STATIC is fine.
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(), GL_STATIC_DRAW);

        // 4. upload the triangle indices
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);

        // 5. describe the layout of one Vertex, so the vertex shader can read it.
        //    glVertexAttribPointer(location, how many floats, type, normalize?,
        //                          stride = bytes from one vertex to the next,
        //                          offset = where this field starts inside a vertex)
        //    "location" must match  layout (location = N)  in the vertex shader.

        // location 0 = Position (3 floats, starts at byte 0)
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0);

        // location 1 = Normal (3 floats). offsetof asks the compiler where
        // Normal sits inside Vertex, so you never hard-code byte numbers.
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, Normal));

        // location 2 = TexCoords (2 floats)
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, TexCoords));

        // 6. unbind so later code can't accidentally change this VAO
        glBindVertexArray(0);
    }
};


// =====================================================================
//  STEP 2: MODEL - reads the .obj with Assimp and turns it into Meshes
// =====================================================================
class Model {
public:
    // Bounding box (smallest / biggest corner of the model).
    // WHY: your scan sits ~15 units away from the origin, so later the
    // camera needs its center to aim at it. Start "inside out" so the
    // first vertex always replaces these values.
    glm::vec3 minBound = glm::vec3( 1e9f);
    glm::vec3 maxBound = glm::vec3(-1e9f);

    // counters, only for the printout in main()
    unsigned int vertexCount = 0, triangleCount = 0;

    Model(const string &path)
    {
        loadModel(path);
    }

    size_t meshCount() const        { return meshes.size(); }
    size_t textureCount() const     { return textures_loaded.size(); }

    // Draw(Shader &shader) goes here later: loop over meshes and draw each.

private:
    vector<Mesh>    meshes;            // the model = a list of meshes
    string          directory;         // folder of the .obj, to find textures
    vector<Texture> textures_loaded;   // CACHE: every texture already uploaded.
                                       // Many meshes can share one image; this
                                       // stops it being uploaded more than once.

    // These are inside the class (Model::...) so they can use `meshes`,
    // `directory` etc. As loose functions they couldn't see them.

    void loadModel(const string &path)
    {
        Assimp::Importer importer;

        // Post-process flags = jobs Assimp does for us while loading:
        //   Triangulate      - turn any 4+ sided faces into triangles
        //                      (OpenGL and the geometry shader work in triangles)
        //   FlipUVs          - .obj counts texture rows from the BOTTOM,
        //                      stb_image loads images from the TOP; flip to match
        //   GenSmoothNormals - YOUR SCAN HAS NO NORMALS (no "vn" lines).
        //                      Without this, mNormals is empty and reading it crashes.
        const aiScene *scene = importer.ReadFile(path,
            aiProcess_Triangulate | aiProcess_FlipUVs | aiProcess_GenSmoothNormals);

        // Always check - a wrong path or broken file gives a null scene.
        if (!scene || (scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE) || !scene->mRootNode)
        {
            cout << "ERROR::ASSIMP::" << importer.GetErrorString() << endl;
            return;
        }

        // "test_bodyOBJ/test_body.obj" -> "test_bodyOBJ"
        directory = path.substr(0, path.find_last_of('/'));

        // start walking the tree from the top
        processNode(scene->mRootNode, scene);
    }

    // Assimp stores the model as a TREE of nodes (like folders).
    // Nodes don't hold meshes themselves - they hold index numbers into
    // scene->mMeshes (the real list). So: handle this node's meshes,
    // then call yourself on every child (recursion) until the tree is done.
    // Your scan has one group ("g mesh"), so the tree is tiny, but this
    // works for any model.
    void processNode(aiNode *node, const aiScene *scene)
    {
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

    // Converts ONE Assimp mesh into OUR Mesh (copy data into our structs).
    Mesh processMesh(aiMesh *mesh, const aiScene *scene)
    {
        vector<Vertex>       vertices;
        vector<unsigned int> indices;
        vector<Texture>      textures;

        // --- vertices ---
        for (unsigned int i = 0; i < mesh->mNumVertices; i++)
        {
            Vertex vertex;

            // Assimp has its own vector type (aiVector3D), so copy into glm.
            vertex.Position = glm::vec3(mesh->mVertices[i].x,
                                        mesh->mVertices[i].y,
                                        mesh->mVertices[i].z);

            // safety check, in case a model has no normals
            if (mesh->HasNormals())
                vertex.Normal = glm::vec3(mesh->mNormals[i].x,
                                          mesh->mNormals[i].y,
                                          mesh->mNormals[i].z);
            else
                vertex.Normal = glm::vec3(0.0f);

            // A mesh can have up to 8 sets of texture coordinates; we use set 0.
            // Assimp stores them as 3D, we only need x and y (u, v).
            if (mesh->mTextureCoords[0])
                vertex.TexCoords = glm::vec2(mesh->mTextureCoords[0][i].x,
                                             mesh->mTextureCoords[0][i].y);
            else
                vertex.TexCoords = glm::vec2(0.0f);

            // grow the bounding box to include this point
            minBound = glm::min(minBound, vertex.Position);
            maxBound = glm::max(maxBound, vertex.Position);

            vertices.push_back(vertex);
        }

        // --- indices ---
        // Each face is one triangle (thanks to Triangulate) = 3 vertex numbers.
        for (unsigned int i = 0; i < mesh->mNumFaces; i++)
        {
            aiFace face = mesh->mFaces[i];
            for (unsigned int j = 0; j < face.mNumIndices; j++)
                indices.push_back(face.mIndices[j]);
        }

        // --- textures ---
        // The mesh points to a material (from test_body.mtl). The material
        // lists its images: your "main" material has map_Kd test_body.jpg,
        // which is a DIFFUSE (colour) map. It has no specular map, so that
        // list just comes back empty.
        aiMaterial *material = scene->mMaterials[mesh->mMaterialIndex];

        vector<Texture> diffuseMaps = loadMaterialTextures(material, aiTextureType_DIFFUSE, "texture_diffuse");
        textures.insert(textures.end(), diffuseMaps.begin(), diffuseMaps.end());

        vector<Texture> specularMaps = loadMaterialTextures(material, aiTextureType_SPECULAR, "texture_specular");
        textures.insert(textures.end(), specularMaps.begin(), specularMaps.end());

        vertexCount   += mesh->mNumVertices;
        triangleCount += mesh->mNumFaces;

        // Building the Mesh calls setupMesh() -> data goes to the GPU (STEP 3).
        return Mesh(vertices, indices, textures);
    }

    // Collects every image of one type from a material, uploading new ones.
    vector<Texture> loadMaterialTextures(aiMaterial *mat, aiTextureType type, string typeName)
    {
        vector<Texture> textures;
        for (unsigned int i = 0; i < mat->GetTextureCount(type); i++)
        {
            aiString str;                       // file name, e.g. "test_body.jpg"
            mat->GetTexture(type, i, &str);

            // already uploaded? reuse it instead of loading again
            bool skip = false;
            for (unsigned int j = 0; j < textures_loaded.size(); j++)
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
                texture.id   = TextureFromFile(str.C_Str(), directory);   // STEP 3a
                texture.type = typeName;
                texture.path = str.C_Str();
                textures.push_back(texture);
                textures_loaded.push_back(texture);   // remember it
            }
        }
        return textures;
    }
};


// =====================================================================
//  STEP 1: WINDOW
// =====================================================================

// GLFW calls this whenever the window is resized, so OpenGL draws into
// the whole new area instead of the old size.
void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    glViewport(0, 0, width, height);
}

int main()
{
    // --- 1a. start GLFW and describe the OpenGL we want ---
    glfwInit();
    // OpenGL 3.3: the version LearnOpenGL uses, and it has geometry shaders.
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    // CORE profile = only modern OpenGL (shaders + buffers), none of the
    // old fixed-function calls. Forces you to do it the modern way.
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    // --- 1b. create the window (this also creates the OpenGL "context":
    //         the state OpenGL keeps for this window) ---
    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "glitchbending", NULL, NULL);
    if (window == NULL)
    {
        cout << "Failed to create GLFW window" << endl;
        glfwTerminate();
        return -1;
    }
    // make it the active context - all OpenGL calls now go to this window
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

    // --- 1c. load OpenGL functions with glad ---
    // On Windows, modern OpenGL functions live in your graphics driver and
    // have to be looked up at runtime. glad does that lookup, using GLFW's
    // glfwGetProcAddress. It MUST come after glfwMakeContextCurrent:
    // without an active context there's nothing to look them up from.
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        cout << "Failed to initialize GLAD" << endl;
        return -1;
    }

    // Depth test: when triangles overlap, keep the one nearest the camera.
    // Without it, back parts of the body can draw over the front.
    glEnable(GL_DEPTH_TEST);

    // --- STEP 2 + 3: load the scan ---
    // Must be AFTER glad: building each Mesh calls OpenGL (setupMesh,
    // TextureFromFile), which only works once functions are loaded.
    // The path is relative to the folder the program runs in;
    // run.bat runs it from the opengl.c++ folder.
    Model body("test_bodyOBJ/test_body.obj");

    glm::vec3 center = (body.minBound + body.maxBound) * 0.5f;
    cout << "Loaded " << body.meshCount()     << " mesh(es), "
         << body.vertexCount                   << " vertices, "
         << body.triangleCount                 << " triangles, "
         << body.textureCount()                << " texture(s)" << endl;
    cout << "Model center: (" << center.x << ", " << center.y << ", " << center.z << ")" << endl;

    // --- render loop ---
    // Runs once per frame until the window is closed.
    while (!glfwWindowShouldClose(window))
    {
        // input: ESC closes the window
        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
            glfwSetWindowShouldClose(window, true);

        // clear last frame's colour AND depth (depth test needs a fresh start)
        glClearColor(0.05f, 0.05f, 0.05f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // NEXT STEPS go here: shader.use(), set matrices, body.Draw(shader)

        // Double buffering: we draw into a hidden "back" image, then swap it
        // to the screen in one go, so you never see a half-drawn frame.
        glfwSwapBuffers(window);
        // process keyboard/mouse/window events (otherwise the window freezes)
        glfwPollEvents();
    }

    // free everything GLFW created
    glfwTerminate();
    return 0;
}
