#include <string>
#include "colmap/exe/sfm.h"
#include "colmap/util/file.h"
#include "colmap/exe/model.h"

namespace PoseEstimator{
    
    void estimatePose(std::string dir)
    {
        dir = colmap::EnsureTrailingSlash(dir);
        // create folders. It follows the structure in https://sibr.gitlabpages.inria.fr/docs/0.9.6/howto_generate_dataset.html
        colmap::CreateDirIfNotExists(colmap::JoinPaths(dir, "cameras/"));
        colmap::CreateDirIfNotExists(colmap::JoinPaths(dir, "images/"));
        colmap::CreateDirIfNotExists(colmap::JoinPaths(dir, "meshes/"));
        colmap::CreateDirIfNotExists(colmap::JoinPaths(dir, "raw/"));

        string arg0 = std::string("--workspace_path=" + dir);
        string arg1 = std::string("--image_path=" + dir + "images");
        std::vector<const char*> argv = {
            "",
            arg0.c_str(),
            arg1.c_str(),
            "--single_camera=true",
            "--dense=true",
            "--mesher=delaunay" // We need meshed-delaunay.ply (not really but at least I can visualize the reconstruction in meshlab)
        };

        int ok;
        ok = colmap::RunAutomaticReconstructor(argv.size(), const_cast<char**>(argv.data()));
        assert (ok == 0), "Pose estimation failed\n";

        printf("Pose estimation succeeded\n");
        // Colmap is +X, -Y, +Z and openGL is +X, +Y, -Z
        arg0 = std::string("--input_path=" + dir + "sparse/0/");
        arg1 = std::string("--output_path=" + dir + "cameras/");
        argv = {
            "",
            arg0.c_str(),
            arg1.c_str(),
            "--output_type=Bundler",
            "--skip_distortion=true"
        };
        colmap::RunModelConverter(argv.size(), const_cast<char**>(argv.data()));
        std::filesystem::rename(colmap::JoinPaths(dir, "cameras", ".bundle.out"), colmap::JoinPaths(dir, "cameras", "bundle.out"));
        std::filesystem::rename(colmap::JoinPaths(dir, "cameras", ".list.txt"), colmap::JoinPaths(dir, "cameras", "list.txt"));
    }

}