#pragma once
#include "Mesh.hpp"
#include "Utils.hpp"
#include <eigen3/Eigen/Eigenvalues>

class Cube: public Mesh {
public:
    Cube(float size = 1.0f) {
        float half = size / 2.0f;
        // Define 8 vertices of the cube
        vertices = {
            {-half, -half, -half},
            { half, -half, -half},
            { half,  half, -half},
            {-half,  half, -half},
            {-half, -half,  half},
            { half, -half,  half},
            { half,  half,  half},
            {-half,  half,  half}
        };
        // Define 12 triangles (2 per face)
        indices = {
            {0, 1, 2}, {0, 2, 3},
            {6, 5, 4}, {7, 6, 4},
            {5, 1, 0}, {4, 5, 0},
            {7, 3, 2}, {6, 7, 2},
            {0, 3, 7}, {0, 7, 4},
            {6, 2, 1}, {5, 6, 1}
        };
    }

    void fitProxy(const std::vector<glm::vec3>& sfmPts, const std::vector<glm::vec3>& viewdirs) override
    {
        glm::vec3 centroid_sfm = centroid(sfmPts);
        Eigen::Vector3f centroid_sfm_eigen = gv3ev3(centroid_sfm);
        glm::vec3 centroid_vertices = centroid(vertices);
        Eigen::Vector3f centroid_vertices_eigen = gv3ev3(centroid_vertices);
        std::vector<glm::vec3> centered_sfm(sfmPts.size());

        std::transform(sfmPts.begin(), sfmPts.end(), centered_sfm.begin(),
                     [centroid_sfm](const glm::vec3& v) { return v - centroid_sfm; });
        std::vector<glm::vec3> centered_vertices(vertices.size());
        std::transform(vertices.begin(), vertices.end(), centered_vertices.begin(),
                     [centroid_vertices](const glm::vec3& v) { return v - centroid_vertices; });

        // PC of SFM points
        Eigen::MatrixXf X = Eigen::Map<Eigen::Matrix<float, 3, Eigen::Dynamic> >(&centered_sfm[0].x, 3, sfmPts.size());
        Eigen::Matrix3f cov = X * X.transpose() / static_cast<float>(sfmPts.size());
        Eigen::SelfAdjointEigenSolver<Eigen::Matrix3f> eigen_solver(cov);
        Eigen::Matrix3f R = eigen_solver.eigenvectors();
        Eigen::Matrix evalues = eigen_solver.eigenvalues();
        glm::mat3 R_mat = em3gm3(R);

        // Fit a cube to SfM points and scale it by the [2,98] percentile in each direction
        std::vector<float> xcoord(centered_sfm.size());
        std::vector<float> ycoord(centered_sfm.size());
        std::vector<float> zcoord(centered_sfm.size());
        std::transform(centered_sfm.begin(), centered_sfm.end(), xcoord.begin(),
                        [R_mat](const glm::vec3& v) { return (R_mat * v).x; });
        std::transform(centered_sfm.begin(), centered_sfm.end(), ycoord.begin(),
                        [R_mat](const glm::vec3& v) { return (R_mat * v).y; });
        std::transform(centered_sfm.begin(), centered_sfm.end(), zcoord.begin(),
                        [R_mat](const glm::vec3& v) { return (R_mat * v).z; });
        
        // Use quantiles/percentile to avoid outliers
        float low_q = 0.02, high_q = 0.98;
        float minx = quantile<float>(xcoord, low_q);
        float maxx = quantile<float>(xcoord, high_q);
        float miny = quantile<float>(ycoord, low_q);
        float maxy = quantile<float>(ycoord, high_q);
        float minz = quantile<float>(zcoord, low_q);
        float maxz = quantile<float>(zcoord, high_q);

        float xRange = abs(minx - maxx);
        float yRange = abs(miny - maxy);
        float zRange = abs(minz - maxz);

        evalues[0] = xRange;
        evalues[1] = yRange;
        evalues[2] = zRange;

        // Change eigen values to the range in each direction
        Eigen::Matrix<float, 3, 3> S = evalues.matrix().asDiagonal();
        
        // Apply transformation
        for (size_t i = 0; i < centered_vertices.size(); i++) {
            Eigen::Vector3f v = R * S * Eigen::Vector3f(centered_vertices[i].x, centered_vertices[i].y, centered_vertices[i].z) + centroid_sfm_eigen;
            vertices[i] = glm::vec3(v(0), v(1), v(2));
        }
    }
};