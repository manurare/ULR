#pragma once
#include <map>
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include "InputCamera.hpp"

void leftDisplace(InputCamera& cam);
void rightDisplace(InputCamera& cam);
void forwardDisplace(InputCamera& cam);
void backwardDisplace(InputCamera& cam);
void cameraZoom(InputCamera& cam, float zoomAmount);
void upDisplace(InputCamera& cam);
void downDisplace(InputCamera& cam);
void rotate(InputCamera& cam, double xoffset, double yoffset);
std::map<float, int> closestKCams(const InputCamera&, const vector<InputCamera>&, int, glm::mat4*, glm::mat4*);
