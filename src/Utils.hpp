#pragma once
#include <GL/glew.h>
#include "pangolin/image/image_io.h"
#include <algorithm>
#include <string>
#include <glm/glm.hpp>
#include <eigen3/Eigen/Core>

bool is_number(const std::string& s);
void saveTexture(int tid, int w, int h, int id, bool isarray=true);

template<typename T> void vector2PDouble(const std::vector<T> inVec, double** vecArray)
{
    // *vecArray = new double[inVec.size() * 2];
    for(int i=0; i<inVec.size(); i++)
    {
        (*vecArray)[i*2] = inVec[i].x;
        (*vecArray)[i*2 + 1] = inVec[i].y;
    }
}

template<typename T>
T normalize(const T& v)
{
    T result = v;
    float length = glm::length(v);
    if (length > 0.0f)
    {
        result /= length;
    }
    return result;
}

template<typename T>
T centroid(const std::vector<T>& points)
{
    T center(0);
    if (points.empty())
        return center;

    for (const auto& p : points)
    {
        center += p;
    }
    center /= static_cast<float>(points.size());
    return center;
}

template<typename T>
static inline double Lerp(T v0, T v1, T t)
{
    return (1 - t)*v0 + t*v1;
}

// https://stackoverflow.com/questions/11964552/finding-quartiles
template<typename T>
static inline T quantile(const std::vector<T>& inData, T prob)
{

    assert (prob >=0.0 && prob<=1.0);
    assert (inData.size()>0);

    if (1 == inData.size())
    {
        return inData[0];
    }
    std::vector<T> data = inData;
    std::sort(data.begin(), data.end());

    T poi = Lerp<T>(-0.5, data.size() - 0.5, prob);

    size_t left = std::max(int64_t(std::floor(poi)), int64_t(0));
    size_t right = std::min(int64_t(std::ceil(poi)), int64_t(data.size() - 1));

    T datLeft = data.at(left);
    T datRight = data.at(right);

    T quantile = Lerp<T>(datLeft, datRight, poi - left);

    return quantile;
}

template <typename Te, typename Tg>
Tg ev2gv(Te& e)
{
    Tg glmVec;
    for(int i=0; i<e.size(); i++)
        glmVec[i] = e(i);
    return glmVec;
}

template <typename Te, typename Tg>
Te gv2ev(Tg& g)
{
    Te eigenVec;
    for(int i=0; i<g.length(); i++)
        eigenVec(i) = g[i];
    return eigenVec;
}

template <typename Te, typename Tg>
Tg em2gm(Te& e)
{
    Tg glmMat;
    for(int i=0; i<e.cols(); i++)
        for(int j=0; j<e.rows(); j++)
            glmMat[i][j] = e(j,i);
    return glmMat;
}

template <typename Te, typename Tg>
Te gm2em(Tg& g)
{
    Te eigenMat;
    for(int i=0; i<g.length(); i++)
        for(int j=0; j<g[0].length(); j++)
            eigenMat(j,i) = g[i][j];
    return eigenMat;
}

inline glm::vec3 ev3gv3(Eigen::Vector3f e)
{
   return ev2gv<Eigen::Vector3f, glm::vec3>(e);
}

inline glm::mat3 em3gm3(Eigen::Matrix3f e)
{
   return em2gm<Eigen::Matrix3f, glm::mat3>(e);
}

inline Eigen::Vector3f gv3ev3(glm::vec3 g)
{
   return gv2ev<Eigen::Vector3f, glm::vec3>(g);
}

inline Eigen::Matrix3f gm3em3(glm::mat3 g)
{
   return gm2em<Eigen::Matrix3f, glm::mat3>(g);
}