#include <DataParser.hpp>
#include <PoseEstimation.hpp>
#include <cassert>

void RGBtoRGBD(pangolin::TypedImage& in, pangolin::TypedImage& out)
{
    assert((in.fmt.channels == 3) && (out.fmt.channels == 4)), "Either input is not RGB or output RGBA";
    for(int rgb=0, rgbd=0; (rgb<in.w*in.h*3) && (rgbd<in.w*in.h*4); rgb+=3, rgbd+=4) 
    {
        out[rgbd+0] = in[rgb+0];
        out[rgbd+1] = in[rgb+1];
        out[rgbd+2] = in[rgb+2];
        out[rgbd+3] = 255;
    }
}

vector<InputCamera> readCameras(string datasetDir)
{
    vector<InputCamera> out;

    if (datasetDir.back() == '/')
        datasetDir = datasetDir.substr(0, datasetDir.size()-1);
    string datasetFile = datasetDir + "/cameras/bundle.out";
    string imagePath = datasetDir + "/images";
    ifstream fileStream(datasetFile);

    if (!pangolin::FileExists(datasetFile)){
        printf("Estimate camera poses with COLMAP\n");
        PoseEstimator::estimatePose(datasetDir);
        return out;
    }

    string line;
    stringstream ss;

    float scale_factor = 1.0;
    string scaleFFile = imagePath + "/scale_factor.txt";
    if (pangolin::FileExists(scaleFFile))
    {
        ifstream fStream(scaleFFile);
        getline(fStream, line);
        scale_factor = stof(line);
    }
    
    int ncameras;

    getline(fileStream, line); // skip first line
    getline(fileStream, line); // second line is numcameras
    ncameras = stoi(line);

    size_t cam_count=0;
    while (getline(fileStream, line) && cam_count < ncameras){
        ss.clear();
        ss.str(line);
        float f, k1, k2;
        ss >> f;
        ss >> k1;
        ss >> k2;

        glm::mat3 R;
        ss.str("");
        ss.clear(); 
        getline(fileStream, line);
        ss << line;
        getline(fileStream, line);
        ss << line;
        getline(fileStream, line);
        ss << line;
        ss >> R[0][0];
        ss >> R[1][0];
        ss >> R[2][0];
        ss >> R[0][1];
        ss >> R[1][1];
        ss >> R[2][1];
        ss >> R[0][2];
        ss >> R[1][2];
        ss >> R[2][2];
        
        glm::vec3 t;
        ss.clear(); 
        getline(fileStream, line);
        ss.str(line);
        ss >> t[0];
        ss >> t[1];
        ss >> t[2];

        char filename_c[1000];
        snprintf(filename_c, 1000, "/%08zu.jpg", cam_count);
        string imageFile = imagePath + string(filename_c);

        pangolin::TypedImage tmp = pangolin::LoadImage(imageFile);
        pangolin::PixelFormat fmt = pangolin::PixelFormatFromString("RGBA32");
        pangolin::TypedImage img(tmp.w, tmp.h, fmt);
        if (tmp.fmt.format == "RGB24")
        {
            RGBtoRGBD(tmp, img);   
        }
        else img = std::move(tmp);
        InputCamera newcam(scale_factor, f, k1, k2, R, t, std::move(img));

        // populate vector of cameras
        out.push_back(std::move(newcam));

        cam_count++;
    }
    return out;
}


std::tuple<vector<glm::vec3>, vector<glm::ivec3>> readPLY(string datasetDir)
{
    if (datasetDir.back() == '/')
        datasetDir = datasetDir.substr(0, datasetDir.size()-1);
    string datasetFile;
    datasetFile = datasetDir + "/dense/0/meshed-delaunay.ply";
    if (!pangolin::FileExists(datasetFile)) datasetFile = datasetDir + "/meshes/recon.ply";
    ifstream fileStream(datasetFile, std::ios::binary);
    
    string line, word;
    char c;
    vector<char> cline;
    stringstream ss;
    vector<string> format_fields;

    size_t num_vertices=0, num_faces=0, byte_count=0;

    while (fileStream.get(c))
    {
        if (c != '\n') 
        {
            cline.push_back(c);
            continue;
        }
        
        line = string(cline.begin(), cline.end());
        cline = vector<char>();
        ss.clear();
        ss.str(line);
        
        if (line.find("element vertex") != std::string::npos) 
        {
                while(getline(ss, word, ' '))
                {
                    if (is_number(word))
                        num_vertices = atof(word.c_str());
                }
        }

        if (line.find("format") != std::string::npos) 
        {
                while(getline(ss, word, ' '))
                {
                    format_fields.push_back(word);
                }
        }

        if (line.find("element face") != std::string::npos) 
        {
                while(getline(ss, word, ' '))
                {
                    if (is_number(word))
                        num_faces = atof(word.c_str());
                }
        }

        // end_header
        if (line.find("end_header") != std::string::npos) break;
    }

    vector<glm::vec3> vertices;
    vector<glm::ivec3> faces;

    if (format_fields[1] == "ascii")
    {
        for(int lineCount = 0; lineCount<num_vertices && std::getline(fileStream, line); lineCount++)
        {
            ss.clear();
            ss.str(line);
            float x, y, z;
            ss >> x;
            ss >> y;
            ss >> z;
            vertices.push_back(glm::vec3(x, y, z));
        }

        for(int lineCount = 0; lineCount<num_faces && std::getline(fileStream, line); lineCount++)
        {
            ss.clear();
            ss.str(line);
            int nfaces, a, b, c;
            ss >> nfaces;
            ss >> a;
            ss >> b;
            ss >> c;
            faces.push_back(glm::vec3(a, b, c));
        }

    }
    else
    {
        for (int i=0; i<num_vertices; i++){
            float values[3];
            fileStream.read(reinterpret_cast<char*>(values), sizeof(values));

            glm::vec3 v {values[0], values[1], values[2]};
            vertices.push_back(v);
        }

        for (int i=0; i<num_faces; i++){
            int32_t values[3];
            u_char nfaces;
            fileStream.read(reinterpret_cast<char*>(&nfaces), 1);
            fileStream.read(reinterpret_cast<char*>(values), sizeof(values));

            glm::ivec3 v {values[0], values[1], values[2]};
            faces.push_back(v);
        }

    }
        
        assert(vertices.size() == num_vertices);
        assert(faces.size() == num_faces);

        return {vertices, faces};
}