#include "IRenderer.hpp"
#include "Globals.hpp"
#include "Window.hpp"

class RendererULR : public IRenderer
{
private:
    Shader shaderULR1, shaderULR2;
    GLuint& depthTexture;
    GLuint textureArray[2]; // 0 for reading, 1 for writing
    GLuint bfield_fbo[2];
    int lastWrittenIdx = 1;
    GLuint quad_vbo, quad_vao;
    GLint allocImGridVBOBytes, maxAllocImGridVBOBytes;
    bool fixedGeometry;
    float quad[24] = { // vertex attributes for a quad that fills the entire screen in Normalized Device Coordinates.
        // positions   // texCoords
        -1.0f,  1.0f,  0.0f, 1.0f,
        -1.0f, -1.0f,  0.0f, 0.0f,
         1.0f, -1.0f,  1.0f, 0.0f,

        -1.0f,  1.0f,  0.0f, 1.0f,
         1.0f, -1.0f,  1.0f, 0.0f,
         1.0f,  1.0f,  1.0f, 1.0f
    };

    GLenum buffers[MAX_NEIGHBOURS] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1, GL_COLOR_ATTACHMENT2, GL_COLOR_ATTACHMENT3,
                                      GL_COLOR_ATTACHMENT4, GL_COLOR_ATTACHMENT5, GL_COLOR_ATTACHMENT6, GL_COLOR_ATTACHMENT7};

public:
    const Mesh& proxy;


    RendererULR(InputCamera& camera, Mesh& mesh, GLuint& depthTexture, bool fixedGeometry) : IRenderer(camera), depthTexture(depthTexture), proxy(mesh), fixedGeometry(fixedGeometry)
    {
        shaderULR1 = Shader("src/shaders/vert_ulr1.glsl", "src/shaders/frag_ulr1.glsl");
        shaderULR2 = Shader("src/shaders/vert_ulr2.glsl", "src/shaders/frag_ulr2.glsl");

        // Quad VAO for the blending field
        glGenVertexArrays(1, &quad_vao);
        glGenBuffers(1, &quad_vbo);
        glBindVertexArray(quad_vao);
        glBindBuffer(GL_ARRAY_BUFFER, quad_vbo);
        glBufferData(GL_ARRAY_BUFFER, sizeof(quad), quad, GL_STATIC_DRAW);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
        glBindVertexArray(0);

        // image grid VAO
        glGenVertexArrays(1, &vao);
        glGenBuffers(1, &vbo);
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, sizeof(glm::vec3) * proxy.vertices.size(), &proxy.vertices[0].x, GL_STATIC_DRAW);
        glGetBufferParameteriv(GL_ARRAY_BUFFER, GL_BUFFER_SIZE, &allocImGridVBOBytes);
        maxAllocImGridVBOBytes = allocImGridVBOBytes;
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), (void*)0); // 3D view coords
        glGenBuffers(1, &ebo);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, proxy.indices.size() * sizeof(glm::ivec3), &proxy.indices[0].x, GL_STATIC_DRAW);
        glBindVertexArray(0);


        /*************** Ping pong textures *****************/
        for (int i=0; i<2; i++)
        {
            glGenTextures(1, &textureArray[i]);
            glBindTexture(GL_TEXTURE_2D_ARRAY, textureArray[i]);
            glTexStorage3D(GL_TEXTURE_2D_ARRAY, 1, GL_RGBA32F, camera.img.w, camera.img.h, MAX_NEIGHBOURS); // MAX NEIGHBOURS
            // Always set reasonable texture parameters
            glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
            // Regions outside the texture will be filled with border color 
            glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);//GL_CLAMP_TO_BORDER); //GL_REPEAT
            glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
            glBindTexture(GL_TEXTURE_2D_ARRAY, 0);
        }

        // Attach textures to FBOs
        // First FBO reads 0 and write 1, second FBO reads 1 and writes 0
        for (int i=0; i<2; i++)
        {
            glGenFramebuffers(1, &bfield_fbo[i]);
            glBindFramebuffer(GL_FRAMEBUFFER, bfield_fbo[i]);
            
            // attach layer j of texture array to color attachment j
            for (int j=0; j<MAX_NEIGHBOURS; j++)
            {
                glFramebufferTextureLayer(GL_DRAW_FRAMEBUFFER, buffers[j], textureArray[i], 0, j);
            }

            if(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE)
            {
                glBindFramebuffer(GL_FRAMEBUFFER, 0); 
                std::cout << "Framebuffer is complete" << std::endl;
            }
        }
    }

    void render(const vector<InputCamera>& cameras, std::map<float, int> dists, MyWindow& window)
    {
        // Update VBO and IBO when using proxy
        update();

        // First pass build the blending field
        firstPass(cameras, dists, window.k);
        GLenum e = glGetError(); if (e!=GL_NO_ERROR) std::cerr<<e<<"\n";
        
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glViewport(0, 0, camera.img.w, camera.img.h);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glBindVertexArray(vao);
        GLint vp [4];
        glGetIntegerv (GL_VIEWPORT, vp); // x, y, width, height
        //https://stackoverflow.com/questions/25252512/how-can-i-pass-multiple-textures-to-a-single-shader
        shaderULR2.use();
        shaderULR2.setMat4("currView", camera.view);
        shaderULR2.setMat4("currProjection", camera.perspective);
        shaderULR2.setVec2("viewport", glm::vec2(vp[2], vp[3]));
        shaderULR2.setBool("showWeights", window.showWeights);
        shaderULR2.setBool("showDepth", window.justDepth);
        shaderULR2.setBool("fixedGeometry", fixedGeometry);
        shaderULR2.setInt("NEIGHBOURS", window.k);

        glActiveTexture(GL_TEXTURE0 + 0); // Texture unit 0
        glBindTexture(GL_TEXTURE_2D_ARRAY, textureArray[lastWrittenIdx]);

        glActiveTexture(GL_TEXTURE0 + 1); // Texture unit 1
        glBindTexture(GL_TEXTURE_2D, depthTexture);

        glDrawElements(GL_TRIANGLES, proxy.indices.size() * 3, GL_UNSIGNED_INT, 0);
        e = glGetError(); if (e!=GL_NO_ERROR) std::cerr<<e<<"\n";
        if (window.polygonMode)
        {
            glDisable(GL_DEPTH_TEST);
            glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
            shaderULR2.setBool("wireframe", true);
            glDrawElements(GL_TRIANGLES, proxy.indices.size() * 3, GL_UNSIGNED_INT, 0);
            glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
            shaderULR2.setBool("wireframe", false);
        }
    }

    void update() override
    {
        if (fixedGeometry)
        {
            return;
        }
        // https://www.reddit.com/r/opengl/comments/1ffcdyb/fastest_way_to_upload_vertex_data_to_gpu_every/
        if (maxAllocImGridVBOBytes < sizeof(glm::vec3) * proxy.vertices.size())
        {
            glBindBuffer(GL_ARRAY_BUFFER, vbo);
            glBufferData(GL_ARRAY_BUFFER, sizeof(glm::vec3) * proxy.vertices.size(), &proxy.vertices[0][0], GL_STATIC_DRAW);
            glGetBufferParameteriv(GL_ARRAY_BUFFER, GL_BUFFER_SIZE, &allocImGridVBOBytes);
            glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
            glBufferData(GL_ELEMENT_ARRAY_BUFFER, proxy.indices.size() * sizeof(glm::ivec3), &proxy.indices[0].x, GL_STATIC_DRAW);
            maxAllocImGridVBOBytes = allocImGridVBOBytes;
        }
        else
        {
            glBindBuffer(GL_ARRAY_BUFFER, vbo);
            glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(glm::vec3) * proxy.vertices.size(), &proxy.vertices[0][0]);
            glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
            glBufferSubData(GL_ELEMENT_ARRAY_BUFFER, 0, proxy.indices.size() * sizeof(glm::ivec3), &proxy.indices[0].x);
        }
    }

    void firstPass(const vector<InputCamera>& cameras, const std::map<float, int> dists, int k)
    {
        // Clear textures.
        GLenum e = glGetError(); if (e!=GL_NO_ERROR) std::cerr<<e<<"\n";

        // The alpha component stores the penalty weight. Initialize as infinity. 
        GLfloat clearColor[4] = {1.0, 1.0, 1.0, FLT_MAX}; 
        glBindFramebuffer(GL_FRAMEBUFFER, bfield_fbo[0]);
        glDrawBuffers(MAX_NEIGHBOURS, buffers);
        for (int i=0; i<MAX_NEIGHBOURS; i++) glClearBufferfv(GL_COLOR, i, clearColor);

        glBindFramebuffer(GL_FRAMEBUFFER, bfield_fbo[1]);
        glDrawBuffers(MAX_NEIGHBOURS, buffers);
        for (int i=0; i<MAX_NEIGHBOURS; i++) glClearBufferfv(GL_COLOR, i, clearColor);

        e = glGetError(); if (e!=GL_NO_ERROR) std::cerr<<e<<"\n";
        int pass = 0;
        int ping = 0, pong = 1;
        for (auto it = dists.begin(); it != dists.end(); ++it)
        {
            glBindFramebuffer(GL_FRAMEBUFFER, bfield_fbo[ping]);
            glViewport(0, 0, camera.img.w, camera.img.h);

            GLenum st = glCheckFramebufferStatus(GL_FRAMEBUFFER);
            if (st != GL_FRAMEBUFFER_COMPLETE) { std::cerr<<"FBO incomplete: "<<st<<"\n"; }
            glDrawBuffers(MAX_NEIGHBOURS, buffers);
            
            shaderULR1.use();
            glBindVertexArray(quad_vao);

            int idx = it->second;
            auto srcCam = cameras[idx];

            shaderULR1.setMat4("currViewInv", camera.lookat);
            shaderULR1.setMat4("currProjectionInv", camera.perspectiveInv);
            shaderULR1.setMat4("srcView", srcCam.view);
            shaderULR1.setMat4("srcProjection", srcCam.perspective);
            shaderULR1.setInt("NEIGHBOURS", k);
            shaderULR1.setBool("flipY", srcCam.view[1][1] < 0);

            assert (srcCam.texRGBA != 0), "Error: current source camera has no textureID assigned.";

            glActiveTexture(GL_TEXTURE0 + 0); // Texture unit 0
            glBindTexture(GL_TEXTURE_2D, srcCam.texRGBA);

            glActiveTexture(GL_TEXTURE0 + 1); // Texture unit 1
            glBindTexture(GL_TEXTURE_2D, depthTexture);

            glActiveTexture(GL_TEXTURE0 + 2); // Texture unit 2
            glBindTexture(GL_TEXTURE_2D_ARRAY, textureArray[pong]);

            e = glGetError(); 
            if (e!=GL_NO_ERROR) 
                std::cerr<<e<<"\n";
            glDrawArrays(GL_TRIANGLES, 0, 6);
            
            std::swap(ping, pong);
            pass++;
        }
        lastWrittenIdx = (pass % 2) == 0 ? 0 : 1;
    }
};