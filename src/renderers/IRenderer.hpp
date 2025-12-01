#pragma once
#include <GL/glew.h>
#include "meshes/Mesh.hpp"
#include "Shader.hpp"
#include "InputCamera.hpp"
#include "Utils.hpp"

class IRenderer
{
public:
    IRenderer(InputCamera& camera) : camera(camera) {}
    virtual void render(){};
    virtual void update(){};
    void deleteRenderer()
    {
        glDeleteVertexArrays(1, &vao);
        glDeleteBuffers(1, &vbo);
        glDeleteBuffers(1, &ebo);
    }

    GLuint vao, vbo, ebo;
    const InputCamera& camera;
};