#pragma once
#include "Globals.hpp"
#include <glm/glm.hpp>
#include <GL/glew.h>
#include <vector>
#include <memory>
#include <iostream>
#include <glm/gtc/type_ptr.hpp>
#include <glm/ext/matrix_projection.hpp>
#include <glm/gtc/matrix_access.hpp>
#include "triangle.h"
#include "Utils.hpp"
#include "InputCamera.hpp"
#include "meshes/Mesh.hpp"
#include "meshes/Cube.hpp"
#include "meshes/Plane.hpp"
#include <eigen3/Eigen/Eigenvalues>

Plane latticeGridFrom3DPoints(std::vector<glm::vec3>, std::vector<glm::vec3>, std::vector<glm::vec3>);
std::unique_ptr<Mesh> shapeFromPoses(const std::vector<glm::vec3>&, const std::vector<glm::vec3>&, const std::vector<glm::vec3>&);
std::tuple<int, int> triangulation(Mesh&, const InputCamera&, vector<glm::ivec3>*, vector<glm::vec3>*);
void triangulateGridProxyCenters(double*, size_t, int**, int*);
std::vector<glm::vec3> imagePlaneCoordsView(glm::vec4, glm::mat4);
std::vector<glm::vec3> rayProxyIntersection(Mesh&, std::vector<glm::vec3>, glm::vec3 ogin);
glm::mat3x3 makeRotfromDirs( glm::vec3, glm::vec3);

class Triangle{
public:
    glm::vec3 a, b, c;
    Triangle(glm::vec3 a, glm::vec3 b, glm::vec3 c) : a(a), b(b), c(c) {}
    Triangle() = default;
};