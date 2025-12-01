#pragma once
#include <fstream>
#include <Utils.hpp>
#include <InputCamera.hpp>
#include <sstream>
#include <iostream>
#include <pangolin/image/image_io.h>
#include <pangolin/utils/file_utils.h>
#define GLM_ENABLE_EXPERIMENTAL
#include "glm/gtx/string_cast.hpp"

vector<InputCamera> readCameras(string datasetDir);
std::tuple<vector<glm::vec3>, vector<glm::ivec3>> readPLY(string datasetDir);