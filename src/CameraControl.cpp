#include "CameraControl.hpp"

float delta = 0.2f;
void leftDisplace(InputCamera& cam)
{
    cam.C += -glm::row(cam.R, 0) * delta;
    cam.t = -cam.R *  cam.C;
    cam.lookatMatrix();
}

void rightDisplace(InputCamera& cam)
{
    cam.C += glm::row(cam.R, 0) * delta;
    cam.t = -cam.R *  cam.C;
    cam.lookatMatrix();
}

void cameraZoom(InputCamera& cam, float zoomAmount)
{
    cam.C += glm::row(cam.R, 2) * zoomAmount;
    cam.t = -cam.R *  cam.C;
    cam.lookatMatrix();
}

void forwardDisplace(InputCamera& cam)
{
    cam.C += glm::row(cam.R, 2) * delta;
    cam.t = -cam.R *  cam.C;
    cam.lookatMatrix();
}

void backwardDisplace(InputCamera& cam)
{
    cam.C -= glm::row(cam.R, 2) * delta;
    cam.t = -cam.R *  cam.C;
    cam.lookatMatrix();
}

void upDisplace(InputCamera& cam)
{
    cam.C -= glm::row(cam.R, 1) * delta;
    cam.t = -cam.R *  cam.C;
    cam.lookatMatrix();
}

void downDisplace(InputCamera& cam)
{
    cam.C += glm::row(cam.R, 1) * delta;
    cam.t = -cam.R *  cam.C;
    cam.lookatMatrix();
}

void rotate(InputCamera& cam, double xoffset, double yoffset)
{
    // check `viewrotate_apply` in blender/source/blender/editors/space_view3d/view3d_navigate_view_rotate.cc
    // https://gamedev.stackexchange.com/questions/136174/im-rotating-an-object-on-two-axes-so-why-does-it-keep-twisting-around-the-thir
    glm::mat4 R = glm::mat4(1.0f);
    // rotation around local axes.
    R = glm::rotate(R, (float)xoffset, glm::row(cam.R, 1));
    R = glm::rotate(R, (float)yoffset, glm::row(cam.R, 0));
    // rotate lookDir
    auto lookDir = -glm::row(cam.R * glm::transpose(glm::mat3(R)), 2);
    // camera must not roll around lookDir, which means that lookDir 
    // must be coplanar to fixed world up (0,-1,0)
    auto rightDir = glm::normalize(glm::cross(lookDir, glm::vec3(0,-1,0)));
    auto upDir = glm::cross(rightDir, lookDir);
    printf("%f, %f, %f\n", upDir[0], upDir[1], upDir[2]);
    cam.R = glm::mat3(glm::vec3(rightDir[0], upDir[0], -lookDir[0]), 
                      glm::vec3(rightDir[1], upDir[1], -lookDir[1]), 
                      glm::vec3(rightDir[2], upDir[2], -lookDir[2]));
    cam.C = glm::mat3(R) * cam.C;
    cam.t = -cam.R * cam.C;
    cam.lookatMatrix();
}

std::map<float, int> closestKCams(const InputCamera& currCamera, const vector<InputCamera>& cameras, int k, glm::mat4* kViews, glm::mat4* kProjections)
{
    GLenum err;
    std::map<float, int> dists; // distance, index
    vector<float> angles, offCenter;
    float dist;
    float weight = 0.7;
    for(int i = 0; i < cameras.size(); i++)
    {
        offCenter.push_back(glm::length(currCamera.C - cameras[i].C));
        angles.push_back(1-glm::dot(glm::row(currCamera.R, 2), glm::row(cameras[i].R, 2)));
    }

    float max_offCenter = *std::max_element(offCenter.begin(), offCenter.end());
    for (auto& d : offCenter) d /= max_offCenter; // normalize to [0, 1]

    for (int i = 0; i < cameras.size(); i++)
    {
        dist = weight*offCenter[i] + (1-weight) * angles[i]; // simple metric combining distance and angle
        dists.insert({dist, i});
    }
    return dists;
}