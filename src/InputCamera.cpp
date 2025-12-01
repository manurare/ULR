#include <InputCamera.hpp>

InputCamera::InputCamera(float sf, float _focal, float _k1, float _k2, glm::mat3 _R, glm::vec3 _t, pangolin::TypedImage _img)
{
    //assign img
    img = pangolin::TypedImage(std::move(_img));

    focal = _focal;
    scale_factor = sf;
    int width = int(img.w / scale_factor + 0.5);
    int height = int(img.h / scale_factor + 0.5);

    fovx = atan(width * 0.5 / focal) * 2;
    fovy = atan(height * 0.5 / focal) * 2;

    // https://www.cs.cornell.edu/~snavely/bundler/bundler-v0.4-manual.html#S6
    R = _R;
    t = _t;
    C = -glm::transpose(R) * _t;
    lookatMatrix();
    perspectiveMatrix();
}

void InputCamera::assignTextureID(std::vector<float>& depthValues)
{
    if (texRGBA != 0)
        return;

    std::vector<float> rgbd(img.w*img.h*4);
    for (int i=0; i<img.w*img.h; i++)
    {
        rgbd[4*i+0] = img[4*i+0] / 255.0;
        rgbd[4*i+1] = img[4*i+1] / 255.0;
        rgbd[4*i+2] = img[4*i+2] / 255.0;
        rgbd[4*i+3] = depthValues[i];
    }

    // create texture
    glGenTextures(1, &texRGBA);
    glBindTexture(GL_TEXTURE_2D, texRGBA);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA32F, img.w, img.h, 0, GL_RGBA, GL_FLOAT, rgbd.data());
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    // CL_CLAMP_TO_EDGE, forces it to only sample pixels from the actual texture
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); 
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    // saveTexture(texRGBA, img.w, img.h, 0, false);
    glBindTexture(GL_TEXTURE_2D, 0);
}

InputCamera::InputCamera(const InputCamera& c)
{
    this->focal = c.focal;
    this->fovx = c.fovx;
    this->fovy = c.fovy;
    this->R = c.R;
    this->C = c.C;
    this->t = c.t;
    this->perspective = c.perspective;
    this->perspectiveInv = c.perspectiveInv;
    this->lookat = c.lookat;
    this->view = c.view;
    this->img = pangolin::TypedImage(); // create null image
    this->img.w = c.img.w;
    this->img.h = c.img.h;
    this->texRGBA = c.texRGBA;
}

InputCamera::InputCamera(InputCamera&& c) noexcept
{
    this->focal = c.focal;
    this->fovx = c.fovx;
    this->fovy = c.fovy;
    this->R = c.R;
    this->C = c.C;
    this->t = c.t;
    this->perspective = c.perspective;
    this->perspectiveInv = c.perspectiveInv;
    this->lookat = c.lookat;
    this->view = c.view;
    this->texRGBA = c.texRGBA;
    this->img = pangolin::TypedImage(std::move(c.img));
}

InputCamera& InputCamera::operator=(const InputCamera& c)
{
    if (this != &c) // self-assignment check
    {
        this->focal = c.focal;
        this->fovx = c.fovx;
        this->fovy = c.fovy;
        this->R = c.R;
        this->C = c.C;
        this->t = c.t;
        this->perspective = c.perspective;
        this->perspectiveInv = c.perspectiveInv;
        this->lookat = c.lookat;
        this->view = c.view;
        this->img = pangolin::TypedImage(); // create null image
        this->img.w = c.img.w;
        this->img.h = c.img.h;
        this->texRGBA = c.texRGBA;
    }
    return *this;
}

InputCamera& InputCamera::operator=(InputCamera&& c)
{
    this->focal = c.focal;
    this->fovx = c.fovx;
    this->fovy = c.fovy;
    this->R = c.R;
    this->C = c.C;
    this->t = c.t;
    this->perspective = c.perspective;
    this->perspectiveInv = c.perspectiveInv;
    this->lookat = c.lookat;
    this->view = c.view;
    this->img = pangolin::TypedImage(std::move(c.img));
    this->texRGBA = c.texRGBA;
    return *this;
}

void InputCamera::lookatMatrix()
{
    glm::mat4 view = glm::mat4(1.0f);
    view[0][0] = this->R[0][0]; view[0][1] = this->R[0][1]; view[0][2] = this->R[0][2];
    view[1][0] = this->R[1][0]; view[1][1] = this->R[1][1]; view[1][2] = this->R[1][2];
    view[2][0] = this->R[2][0]; view[2][1] = this->R[2][1]; view[2][2] = this->R[2][2];
    view[3][0] = this->t[0];   view[3][1] = this->t[1];   view[3][2] = this->t[2];
    this->view = view;
    this->lookat = glm::inverse(this->view);
}

void InputCamera::perspectiveMatrix()
{
    float aspect = (this->img.w*1.0f) / this->img.h;

    // t,b,r,l of frustum at near plane
    float top = this->nearPlane * tan(this->fovy * 0.5);
    float bot = -top;
    float right = top * aspect;
    float left = bot * aspect;
    this->perspective = glm::frustumRH_NO(left, right, bot, top, this->nearPlane, this->farPlane);
    this->perspectiveInv = glm::inverse(this->perspective);
}

vector<glm::vec3> InputCamera::world2ViewNear(vector<glm::vec3> worldPoints) const
{
   vector<glm::vec3> out;
   for(auto el : worldPoints)
   {
        glm::vec4 homEl {el, 1.0f};
        glm::vec4 pView = this->view * homEl;
        glm::vec4 pPrime = this->perspective * this->view * homEl;

        if (pPrime[0] <= pPrime[3] && pPrime[0] >= -pPrime[3] && pPrime[1] <= pPrime[3] && pPrime[1] >= -pPrime[3] && pPrime[2] <= pPrime[3] && pPrime[2] >= -pPrime[3])
        {
            pView /= abs(pView[2]); // abs otherwise we flip sign
            pView *= this->nearPlane; // set z to near plane
            out.push_back(pView);
        }
   }
   return out;
}

vector<glm::vec3> InputCamera::world2ViewNearAndTex(vector<glm::vec3> worldPoints, glm::vec4 viewport) const
{
   vector<glm::vec3> out;
   for(auto el : worldPoints)
   {
        glm::vec4 homEl {el, 1.0f};
        glm::vec4 pView = this->view * homEl;
        glm::vec4 pPrime = this->perspective * this->view * homEl;
        glm::vec3 texCoord;

        if (pPrime[0] <= pPrime[3] && pPrime[0] >= -pPrime[3] && pPrime[1] <= pPrime[3] && pPrime[1] >= -pPrime[3] && pPrime[2] <= pPrime[3] && pPrime[2] >= -pPrime[3])
        {
            texCoord = glm::project(glm::vec3(pPrime[0] / pPrime[3], pPrime[1] / pPrime[3], pPrime[2] / pPrime[3]), glm::mat4x4(1), glm::mat4x4(1), viewport);
            pView /= abs(pView[2]); // abs otherwise we flip sign
            pView *= (abs(this->nearPlane) + 1e-6f); // set z to near plane
            out.push_back(glm::vec3{pView[0], pView[1], pView[2]});
        }
   }
   return out;
}

vector<glm::vec3> InputCamera::world2View(vector<glm::vec3> worldPoints) const
{
   vector<glm::vec3> out;
   for(auto el : worldPoints)
   {
        glm::vec4 homEl {el, 1.0f};
        glm::vec4 pView = this->view * homEl;
        glm::vec4 pPrime = this->perspective * this->view * homEl;

        if (pPrime[0] <= pPrime[3] && pPrime[0] >= -pPrime[3] && pPrime[1] <= pPrime[3] && pPrime[1] >= -pPrime[3] && pPrime[2] <= pPrime[3] && pPrime[2] >= -pPrime[3])
        {
            out.push_back(pView);
        }
   }
   return out;
}

glm::vec4 InputCamera::world2View(glm::vec3 el) const
{
   glm::vec4 homEl {el, 1.0f};
   glm::vec4 pView = this->view * homEl;
   return pView;
}

glm::vec4 InputCamera::world2Clip(glm::vec3 el) const
{
   glm::vec4 homEl {el, 1.0f};
   glm::vec4 pPrime = this->perspective * this->view * homEl;
   glm::vec4 pClip = pPrime / pPrime[3];
   return pClip;
}


vector<glm::vec3> InputCamera::view2World(vector<glm::vec3> viewPoints) const
{
   vector<glm::vec3> out;
   for(auto el : viewPoints)
   {
        glm::vec4 homEl {el, 1.0f};
        glm::vec4 pWorld = this->lookat * homEl;
        out.push_back(pWorld);
   }
   return out;
}

vector<glm::vec3> InputCamera::view2NDC(vector<glm::vec3> viewPoints) const
{
   vector<glm::vec3> out;
   for(auto el : viewPoints)
   {
        glm::vec4 homEl {el, 1.0f};
        glm::vec4 pPrime = this->perspective * this->lookat * homEl;

        if (pPrime[0] <= pPrime[3] && pPrime[0] >= -pPrime[3] && pPrime[1] <= pPrime[3] && pPrime[1] >= -pPrime[3] && pPrime[2] <= pPrime[3] && pPrime[2] >= -pPrime[3])
        {
            out.push_back(pPrime);
        }
   }
   return out;
}

vector<glm::vec3> InputCamera::world2NDCNear(vector<glm::vec3> worldPoints) const
{
   vector<glm::vec3> out;
   for(auto el : worldPoints)
   {
        glm::vec4 homEl {el, 1.0f};
        glm::vec4 pPrime = this->perspective * this->view * homEl;

        if (pPrime[0] <= pPrime[3] && pPrime[0] >= -pPrime[3] && pPrime[1] <= pPrime[3] && pPrime[1] >= -pPrime[3] && pPrime[2] <= pPrime[3] && pPrime[2] >= -pPrime[3])
        {
            pPrime /= pPrime[3];
            pPrime *= this->nearPlane;
            out.push_back(pPrime);
        }
   }
   return out;
}

vector<glm::vec3> InputCamera::NDC2World(vector<glm::vec3> NDCPoints) const
{
   vector<glm::vec3> out;

   for(auto el : NDCPoints)
   {
        glm::vec4 homEl {el, 1.0f};
        glm::vec4 pView =  this->perspectiveInv * homEl;
        pView /= pView[3];
        glm::vec4 pWorld =  this->lookat * homEl;
        pWorld /= pWorld[3];
        out.push_back(pWorld);
   }
   return out;
}

vector<glm::vec3> InputCamera::NDC2View(vector<glm::vec3> NDCPoints) const
{
   vector<glm::vec3> out;

   for(auto el : NDCPoints)
   {
        glm::vec4 homEl {el, 1.0f};
        glm::vec4 pView =  this->perspectiveInv * homEl;
        pView /= pView[3];
        out.push_back(pView);
   }
   return out;
}