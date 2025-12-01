#include "Utils.hpp"

bool is_number(const std::string& s)
{
    return !s.empty() && std::find_if(s.begin(), 
        s.end(), [](unsigned char c) { return !std::isdigit(c); }) == s.end();
}

template<typename T>
void saveTextureImpl(int tid, int w, int h, int id, bool isarray,
                     int channels, std::pair<GLenum, GLenum> informat,
                     const std::string& outformat, const std::string& ext)
{
    for (int n = 0; n < 7; n++)
    {
        std::vector<T> fpixels(w * h * channels);
        std::vector<T> f2pixels(w * h * channels);

        glGetTextureSubImage(
            tid, 0,
            0, 0, n,      // x, y, zlayer
            w, h, 1,
            informat.first,
            informat.second,
            fpixels.size() * sizeof(T),
            fpixels.data()
        );

        if (isarray)
            glGetTextureSubImage(
                tid, 0,
                0, 0, n+1,      // x, y, zlayer
                w, h, 1,
                informat.first,
                informat.second,
                f2pixels.size() * sizeof(T),
                f2pixels.data()
            );

        // normalized depth values
        if constexpr (std::is_same_v<T, float>)
        {
            if (channels == 1)
            {
                std::for_each(fpixels.begin(), fpixels.end(), [](float &val){val = abs(val);});
                float qlow = quantile<float>(fpixels, 0.05);
                float qhigh = quantile<float>(fpixels, 0.95);
                std::for_each(fpixels.begin(), fpixels.end(), [qlow, qhigh](float &val){val = std::clamp(val, qlow, qhigh);
                                                                                        val = (val - qlow) / (qhigh - qlow);});
            }
        }
            
        pangolin::PixelFormat fmt = pangolin::PixelFormatFromString(outformat);
        pangolin::TypedImage img(w, h, fmt);

        float sum = 0.0;
        for (int i = 0; i < w*h*channels; i += channels)
        {
            if (isarray)
            {
                sum += fpixels[i+channels-1];
                bool black = (f2pixels[0] + f2pixels[1] + f2pixels[2]) < 1e-6;

                if (!black)
                assert(fpixels[channels-1] <= f2pixels[channels-1]), "Something wrong!";
            }
            if constexpr (std::is_same_v<T, float>)
            {
                for (int c=i; c<i+channels; c++) img[c] = (unsigned char)(fpixels[c] * 255.0f);
                if (channels == 4)
                    img[i+3] = 255;
            }
            else
            {
                // already bytes
                for (int c=i; c<i+channels; c++) img[c] = fpixels[c];
                if (channels == 4)
                    img[i+3] = 255;
            }
        }

        std::cout << id << " " << sum << std::endl;
        char filename_c[1000];
        snprintf(filename_c, 1000, "/%08d_%d_%d.%s", tid, id, n, ext.c_str());
        std::string file = "debug_imgs" + std::string(filename_c);
        pangolin::SaveImage(img, file, true);

        if (!isarray) break; // exit after one iteration
    }
}

void saveTexture(int tid, int w, int h, int id, bool isarray)
{
    GLint format;
    glGetTextureLevelParameteriv(tid, 0, GL_TEXTURE_INTERNAL_FORMAT, &format);

    int channels;
    std::pair<GLenum, GLenum> informat;
    std::string outformat, ext;

    switch (format)
    {
        case GL_RGB8:
            channels = 3;
            informat = {GL_RGB, GL_UNSIGNED_BYTE};
            outformat = "RGB24";
            ext = "jpg";
            saveTextureImpl<unsigned char>(tid, w, h, id, isarray,
                                           channels, informat,
                                           outformat, ext);
            return;

        case GL_RGBA8:
            channels = 4;
            informat = {GL_RGBA, GL_UNSIGNED_BYTE};
            outformat = "RGBA32";
            ext = "png";
            saveTextureImpl<unsigned char>(tid, w, h, id, isarray,
                                           channels, informat,
                                           outformat, ext);
            return;

        case GL_RGBA32F:
            channels = 4;
            informat = {GL_RGBA, GL_FLOAT};
            outformat = "RGBA32";
            ext = "png";
            saveTextureImpl<float>(tid, w, h, id, isarray,
                                   channels, informat,
                                   outformat, ext);
            return;

        case GL_R32F:
            channels = 1;
            informat = {GL_RED, GL_FLOAT};
            outformat = "GRAY8";
            ext = "png";
            saveTextureImpl<float>(tid, w, h, id, isarray,
                                   channels, informat,
                                   outformat, ext);
            return;

        default:
            std::cerr << "Unsupported texture format\n";
    }
}