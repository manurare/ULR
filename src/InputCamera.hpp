#pragma once
#include "Globals.hpp"
#include <string>
#include <vector>
#include <GL/glew.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_access.hpp>
#include <glm/gtc/matrix_transform.hpp>
#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/string_cast.hpp>
#include <pangolin/image/typed_image.h>
#include "Utils.hpp"

using namespace std;

class InputCamera
{
public:
    InputCamera(){};
    InputCamera(InputCamera&& c) noexcept; // WTF:https://gieseanw.wordpress.com/2020/08/28/friendly-reminder-to-mark-your-move-constructors-noexcept/
    InputCamera(const InputCamera& c);
    InputCamera(float sf, float _focal, float _k1, float _k2, glm::mat3 _R, glm::vec3 _t, pangolin::TypedImage _img);
    ~InputCamera(){};
    InputCamera& operator=(const InputCamera& c);
    InputCamera& operator=(InputCamera&& c);
    vector<glm::vec3> world2View(vector<glm::vec3>) const;
    glm::vec4 world2View(glm::vec3) const;
    glm::vec4 world2Clip(glm::vec3) const;
    vector<glm::vec3> world2ViewNear(vector<glm::vec3>) const;
    vector<glm::vec3> world2ViewNearAndTex(vector<glm::vec3>, glm::vec4) const;
    vector<glm::vec3> world2NDCNear(vector<glm::vec3>) const;
    vector<glm::vec3> view2World(vector<glm::vec3>) const;
    vector<glm::vec3> view2NDC(vector<glm::vec3>) const;
    vector<glm::vec3> NDC2World(vector<glm::vec3>) const;
    vector<glm::vec3> NDC2View(vector<glm::vec3>) const;
    glm::vec3 projectNearPlane(glm::vec3) const;
    void assignTextureID(std::vector<float>&);
    void lookatMatrix();
    void perspectiveMatrix();

    // variables
    float scale_factor = 1.0;
    float focal = 0.0f, fovx = 0.0f, fovy = 0.0f;
    float nearPlane = 0.01f, farPlane=1000.0f;
    glm::mat3 R = glm::mat3(1.0); // world2cam
    glm::vec3 C = glm::vec3(0);
    glm::vec3 t = glm::vec3(0);
    pangolin::TypedImage img;
    glm::mat4 lookat, view, perspective, perspectiveInv = glm::mat4(1.0f);
    GLuint texRGBA = 0, texRGBD;
};