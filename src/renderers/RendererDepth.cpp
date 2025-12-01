#include "IRenderer.hpp"
#include "Globals.hpp"

class RendererDepth : public IRenderer
{
private:
    GLuint depthRenderBuffer, depthTexture, visDepthTexture, checkTex;
    GLuint fbo;
    Mesh& proxy;
    GLint vp[4];
    float* depthmap, *visdepth;
    Shader shaderProgram;

public:
    RendererDepth(InputCamera& camera, Mesh& mesh) : IRenderer(camera), proxy(mesh)
    {
        // create shader for depth rendering
        shaderProgram = Shader("src/shaders/vert_depth.glsl", "src/shaders/frag_depth.glsl");

        glGenVertexArrays(1, &vao);
        glBindVertexArray(vao);

        glGenBuffers(1, &vbo);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, proxy.vertices.size() * sizeof(glm::vec3), &proxy.vertices[0].x, GL_STATIC_DRAW);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), (void*)0); // ensure this matches the attribute at location=0 in the shader
        // element buffer
        glGenBuffers(1, &ebo);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, proxy.indices.size() * sizeof(glm::ivec3), &proxy.indices[0].x, GL_STATIC_DRAW);
        glBindVertexArray(0);

        glGenFramebuffers(1, &fbo);
        glBindFramebuffer(GL_FRAMEBUFFER, fbo);

        // Single channel float texture to store depth in view space
        glGenTextures(1, &depthTexture);
        depthmap = new float[camera.img.w * camera.img.h];
        glBindTexture(GL_TEXTURE_2D, depthTexture);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_R32F, camera.img.w, camera.img.h, 0, GL_RED, GL_FLOAT, NULL);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); 
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, GL_TEXTURE_2D, depthTexture, 0);
        glBindTexture(GL_TEXTURE_2D, 0);

        // Create a depth render buffer. FBOs dont have one by default!!
        glGenRenderbuffers(1, &depthRenderBuffer);
        glBindRenderbuffer(GL_RENDERBUFFER, depthRenderBuffer);  
        glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT32, camera.img.w, camera.img.h);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER,  GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, depthRenderBuffer);
        glBindRenderbuffer(GL_RENDERBUFFER, 0);

        // Single channel float texture to store depth visualization. Drawn with RendererQuad
        glGenTextures(1, &visDepthTexture);
        visdepth = new float[camera.img.w * camera.img.h];
        glBindTexture(GL_TEXTURE_2D, visDepthTexture);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_R32F, camera.img.w, camera.img.h, 0, GL_RED, GL_FLOAT, NULL);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT2, GL_TEXTURE_2D, visDepthTexture, 0);
        glBindTexture(GL_TEXTURE_2D, 0);

        GLenum e = glGetError();
        if(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE)
        {
            glBindFramebuffer(GL_FRAMEBUFFER, 0); 
            std::cout << "Framebuffer is complete" << std::endl;
        }
        else
        {
            std::cout << e <<" Framebuffer INCOMPLETE" << std::endl;
        }
    }

    void render() override
    {
        glBindFramebuffer(GL_FRAMEBUFFER, fbo); // **first** Otherwise changes to GL state affect default framebuffer
        glViewport(0, 0, camera.img.w, camera.img.h);
        glEnable(GL_CULL_FACE);
        glEnable(GL_DEPTH_TEST); // important!

        //https://stackoverflow.com/questions/51030120/concept-what-is-the-use-of-gldrawbuffer-and-gldrawbuffers
        GLenum buffers[] = {GL_NONE, GL_COLOR_ATTACHMENT1, GL_COLOR_ATTACHMENT2};
        glDrawBuffers(3, buffers);

        glClearColor(0.0f, 0.0f, 0.0f, 1.0f); // Red channel is depth=0
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        shaderProgram.use();
        glBindVertexArray(vao);

        shaderProgram.setMat4("view", camera.view);
        shaderProgram.setMat4("projection", camera.perspective);

        glDrawElements(GL_TRIANGLES, proxy.indices.size() * 3, GL_UNSIGNED_INT, 0);
        // glReadBuffer(GL_COLOR_ATTACHMENT1);
        // glReadPixels(0, 0, vp[2], vp[3], GL_RED, GL_FLOAT, depthmap);
        glBindFramebuffer(GL_FRAMEBUFFER, 0); // back to default
        glBindVertexArray(0);
        glDisable(GL_CULL_FACE);
    }

    GLuint& getDepthTexture()
    {
        return depthTexture;
    }

    GLuint& getDepthVisTexture()
    {
        return visDepthTexture;
    }
};