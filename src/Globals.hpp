#pragma once
#include <array>
#include <cassert>
#include <GL/glew.h>

// GL_MAX_COLOR_ATTACHMENTS is 8 according to the spec
#ifndef MAX_NEIGHBOURS
#define MAX_NEIGHBOURS 8
#endif

#ifndef FLT_MAX
#define FLT_MAX 3.402823466e+38
#endif

#ifndef IMAGE_GRID_RES
#define IMAGE_GRID_RES 32
#endif

#ifndef PLANE_PROXY_RES
#define PLANE_PROXY_RES 50
#endif