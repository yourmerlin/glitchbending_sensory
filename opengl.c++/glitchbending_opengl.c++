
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
// i will be using a heart rate sensor BPM (analog signal -> converted to BPM)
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
using namespace std;

// window 
const unsigned int SCR_WIDTH = 800;
const unsigned int SCR_HEIGHT = 600;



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

        Model(const string &path)
        {
            loadModel(path);
        }

        size_t meshCount() const {
            return meshes.size();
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

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        cout << "Failed to initialize GLAD" << endl;
        return -1;
    }

    glEnable(GL_DEPTH_TEST);

    Model body("test_bodyOBJ/test_body.obj");

    glm::vec3 center = (body.minBound + body.maxBound) * 0.5f;
    cout << "Loaded " << body.meshCount()     << " mesh(es), "
         << body.vertexCount                   << " vertices, "
         << body.triangleCount                 << " triangles, "
         << body.textureCount()                << " texture(s)" << endl;
    cout << "Model center: (" << center.x << ", " << center.y << ", " << center.z << ")" << endl;


    // length of the bounding box to place the camera so i can view the whole model
    float size = glm::length(body.maxBound - body.minBound);

    // reads the 3 files + compiles them on the gpu + links them into oen program
    Shader shader("shaders/glitch.vert", "shaders/glitch.frag", "shaders/glitch.geom");


    // normal bpm range is 50-90 bpm 
    // high bpm is < 90 bpm 
    // low bpm is > 50 bpm

    float starting_bpm = 60.0f;
  
    float low_bpm = starting_bpm > 50.0f;
    float normal_bpm = glm::clamp(starting_bpm,50.0f,90.f);
    float high_bpm = starting_bpm < 90.0f;
    


    // time of the previous frame, to measure how long each frame took (dt)
    float lastTime = (float)glfwGetTime();

    while (!glfwWindowShouldClose(window))
    {
 
        // ---- time ---- 
        float now = (float)glfwGetTime();
        float dt = now - lastTime;
        lastTime = now;

        // ---- fake input for heart rate sensor ----
        // will replace when i connect the actual rate ratre sensor 

        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
            glfwSetWindowShouldClose(window, true);
        // can press the arrows to smulate the heart rate sensor input (up = high bpm, down = low bpm, right = normal bpm)
        if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS)
            high_bpm += dt * 15.0f;
        if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS)
            normal_bpm += dt * 10.0f;
        if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS)
            low_bpm += dt * 5.0f;

      
        glClearColor(0.05f, 0.05f, 0.05f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // current window size, so the image doesn't stretch when resized
        int w, h;
        glfwGetFramebufferSize(window, &w, &h);
        if (h == 0) h = 1;   

        glm::mat4 projection = glm::perspective(glm::radians(45.0f),
                                                (float)w / (float)h,
                                                0.01f, size * 10.0f);

        // where the camera is located 
        glm::mat4 view = glm::lookAt(glm::vec3(0.0f, 0.0f, size * 1.2f),
                                     glm::vec3(0.0f, 0.0f, 0.0f),
                                     glm::vec3(0.0f, 1.0f, 0.0f));

        // rotating the model in the center 

        glm::mat4 model = glm::mat4(1.0f);   // 1.0 = "identity", no change
        model = glm::rotate(model, now * 0.5f, glm::vec3(0.0f, 1.0f, 0.0f));
        model = glm::translate(model, -center);

        // ---- glitch shader uniforms ----

        float deleteAmount = glm::clamp((normal_bpm - 60.0f) / 120.0f, 0.0f, 0.6f);

     
        // runs current shader program 
        // sets the uniform var in the shader program 

        shader.use();
        shader.setMat4("projection", projection);
        shader.setMat4("view", view);
        shader.setMat4("model", model);
        shader.setFloat("time", now);
        shader.setFloat("bpm", normal_bpm);
        shader.setFloat("deleteAmount", deleteAmount);

        body.Draw(shader);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}



