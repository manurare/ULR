#pragma once
#include <vector>
#include <glm/glm.hpp>
#include <fstream>

class Mesh {
public:
    Mesh() = default;
    ~Mesh() = default;
    Mesh(const std::vector<glm::vec3>& vertices): vertices(vertices) {}
    Mesh(const std::vector<glm::vec3>& vertices, const std::vector<glm::ivec3>& indices): vertices(vertices), indices(indices) {}
    void decimate();
    virtual void fitProxy(const std::vector<glm::vec3>&, const std::vector<glm::vec3>&) = 0;
    void exportToPLY(std::string filename) const
    {
        // Open the mesh file.
        std::ofstream objFile;
        objFile.open(filename, std::fstream::out);

        objFile << "ply\n";
        objFile << "format ascii 1.0\n";
        objFile << "element vertex " << vertices.size() << "\n";
        objFile << "property float x\n";
        objFile << "property float y\n";
        objFile << "property float z\n";
        objFile << "element face " << indices.size() << "\n";
        objFile << "property list uchar int vertex_index\n";
        objFile << "end_header\n";
        
        for (auto v: vertices) {
            objFile << v.x << " " << v.y << " " << v.z << "\n";
        }
        for (auto i: indices) {
            objFile << "3 " << i.x << " " << i.y << " " << i.z << "\n";
        }
        objFile.close();
    }

    std::vector<glm::vec3> vertices; // Vertex positions
    std::vector<glm::ivec3> indices; // Indices for indexed drawing
};