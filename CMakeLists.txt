cmake_minimum_required(VERSION 3.9.0)
project(ULR)

set(OpenGL_GL_PREFERENCE GLVND)
find_package(OpenGL REQUIRED)
find_package(GLEW REQUIRED)

set(Pangolin_DIR "third_party/Pangolin/")
find_package(Pangolin REQUIRED)

set(colmap_DIR "third_party/colmap/build/install/share/colmap/")
find_package(colmap REQUIRED)

find_package(Eigen3 REQUIRED)

file(GLOB sources ${PROJECT_SOURCE_DIR}/src/*.cpp ${PROJECT_SOURCE_DIR}/src/renderers/*.cpp ${PROJECT_SOURCE_DIR}/src/meshes/*.cpp)
file(GLOB headers ${PROJECT_SOURCE_DIR}/src/*.hpp ${PROJECT_SOURCE_DIR}/src/renderers/*.hpp ${PROJECT_SOURCE_DIR}/src/meshes/*.hpp)

add_executable(main main.cpp ${sources})
target_link_directories(main PUBLIC "third_party/triangle/build")
target_link_libraries(main ${Pangolin_LIBRARIES} ${OPENGL_LIBRARIES} GLEW::glew glfw triangle colmap::colmap ${Eigen_LIBRARIES})
target_include_directories(main PUBLIC "third_party/glm" "third_party/triangle" "src" ${Eigen_INCLUDE_DIRS})