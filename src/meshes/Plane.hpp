#pragma once
#include "Mesh.hpp"
#include "Utils.hpp"
#include <eigen3/Eigen/Eigenvalues>

class Plane: public Mesh {
public:
    Plane(const std::vector<glm::vec3>& vertices, const std::vector<glm::ivec3>& indices): Mesh(vertices, indices) {}
    Plane(float size = 1.0f) {
        float half = size / 2.0f;
        // 4 vertices
        vertices = {
            {-half, half, 0.0f},
            { half, half, 0.0f},
            {-half, -half, 0.0f},
            { half, -half, 0.0f}
        };
        // 2 triangles
        indices = {
            {0, 2, 3}, {2, 1, 3}
        };
    }

    void fitProxy(const std::vector<glm::vec3>& sfmPts, const std::vector<glm::vec3>& viewdirs) override
    {
        // create a XY plane of 3D points
        size_t npoints = sfmPts.size();

        float mean_depth = 0;
        float min_x = INFINITY, max_x = -INFINITY;
        float min_y = INFINITY, max_y = -INFINITY;

        for(auto It = sfmPts.begin(); It != sfmPts.end(); ++It)
        {
            mean_depth += It->z;
            
            //min-max ranges of plane
            if (It->x < min_x) min_x = It->x;
            if (It->x > max_x) max_x = It->x;
            if (It->y < min_y) min_y = It->y;
            if (It->y > max_y) max_y = It->y;
        }
    
        glm::vec3 mean_viewdir(0);
        for (int i=0; i < viewdirs.size(); ++i)
        {
            mean_viewdir += viewdirs[i];
        }
        mean_viewdir /= viewdirs.size();
        mean_viewdir = glm::normalize(mean_viewdir);
        mean_depth /= npoints;

        /*
        * Transform default vertices. Y down, X right
        * Note that the 0,2,3 triangle is CW in world coordinates, since Y is down
        * But it will be CCW in view/camera coordinates after view transform
        */
        vertices[0] = glm::vec3(min_x, max_y, 0.0f); // top-left (WC) bot-left(CC)
        vertices[1] = glm::vec3(max_x, min_y, 0.0f); // bot-right (WC) top-right(CC)
        vertices[2] = glm::vec3(max_x, max_y, 0.0f); // top-right (WC) bot-right(CC)
        vertices[3] = glm::vec3(min_x, min_y, 0.0f); // bot-left (WC) top-left(CC)
        for (auto& vert: vertices)
        {
            // a*x + b*y + c*z - D = 0 ---> z = (D - a*x - b*y) / c
            vert.z = (mean_depth - mean_viewdir.x * vert.x - mean_viewdir.y * vert.y) / mean_viewdir.z;
        }
    }
};