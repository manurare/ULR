#pragma once
#include <GLFW/glfw3.h>
#include "InputCamera.hpp"
#include "CameraControl.hpp"

class MyWindow
{
public:

    MyWindow(InputCamera*& cam, const std::vector<InputCamera>* cams) : currCamera(cam), cameras(cams)
	{
        int x_res = cameras[0][0].img.w;
        int y_res = cameras[0][0].img.h;
	    mWindow = glfwCreateWindow(x_res, y_res, "Window", NULL, NULL);
	    glfwSetWindowUserPointer(mWindow, this);
	    glfwSetInputMode(mWindow, GLFW_STICKY_KEYS, GLFW_TRUE);
	    glfwSetKeyCallback(mWindow, key_callback);
        glfwSetMouseButtonCallback(mWindow, mouseB_callback);
        glfwSetCursorPosCallback(mWindow, mouseC_callback);
        glfwSetScrollCallback(mWindow, mouseS_callback);
	}

	~MyWindow()
	{
	    glfwDestroyWindow(mWindow);
	}

    virtual void key_callback(int key, int scancode, int action, int mods)
    {
        if (key == GLFW_KEY_E && action == GLFW_PRESS)
        {
            justDepth = !justDepth;
        }

        if (key == GLFW_KEY_P && action == GLFW_PRESS)
        {
            polygonMode = !polygonMode;
        }
        if (key == GLFW_KEY_KP_ADD && action == GLFW_PRESS)
        {
            currIndex = (currIndex + 1) % totalCameras;
            *currCamera = (*cameras)[currIndex];
            printf("Current camera index: %d\n", currIndex);
            cameraChanged = true;
        }
        if (key == GLFW_KEY_KP_SUBTRACT && action == GLFW_PRESS)
        {
            // https://stackoverflow.com/questions/1907565/c-and-python-different-behaviour-of-the-modulo-operation
            currIndex = (((currIndex - 1) % totalCameras) + totalCameras) % totalCameras;
            *currCamera = (*cameras)[currIndex];
            printf("Current camera index: %d\n", currIndex);
            cameraChanged = true;
        }

        if ((key == GLFW_KEY_LEFT || key == GLFW_KEY_A) && (action == GLFW_REPEAT || action == GLFW_PRESS))
        {
            leftDisplace(*currCamera);
            cameraChanged = true;
        } 
        if ((key == GLFW_KEY_RIGHT || key == GLFW_KEY_D) && (action == GLFW_REPEAT || action == GLFW_PRESS))
        {
            rightDisplace(*currCamera);
            cameraChanged = true;   
        }
        if ((key == GLFW_KEY_UP || key == GLFW_KEY_W) && (action == GLFW_REPEAT || action == GLFW_PRESS))
        {
            upDisplace(*currCamera);
            cameraChanged = true;
        } 
        if ((key == GLFW_KEY_DOWN || key == GLFW_KEY_S) && (action == GLFW_REPEAT || action == GLFW_PRESS)){
            downDisplace(*currCamera);
            cameraChanged = true;
        }
        if (key == GLFW_KEY_K && action == GLFW_PRESS)
        {
            this->k = min(this->k + 1, MAX_NEIGHBOURS); // MAX_NEIGHBOURS
        }
        if (key == GLFW_KEY_L && action == GLFW_PRESS)
        {
            this->k = max(this->k - 1, 1); // MIN_NEIGHBOURS
        } 
        
        // weight visualization
        if (key == GLFW_KEY_B && action == GLFW_PRESS){
            showWeights = !showWeights;
        }

        printStatus();
    }

    virtual void mouse_callback(int button, int action, int mods)
    {
        if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS)
        {
            dragging = true;
            glfwGetCursorPos(this->mWindow, &mouseX, &mouseY);
        }
        else if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_RELEASE)
        {
            dragging = false;
        }
    }

    virtual void mouseC_callback(double xpos, double ypos)
    {
        if (dragging)
        {
            int height, width;
            glfwGetWindowSize(this->mWindow, &width, &height);
            double xoffset = (mouseX - xpos) / width * glm::pi<double>();
            double yoffset = glm::clamp((mouseY - ypos) / height * 0.5 * glm::pi<double>(), -glm::pi<double>() / 3.0, glm::pi<double>() / 3.0);
            rotate(*currCamera, xoffset, yoffset);
            mouseX = xpos;
            mouseY = ypos;
            cameraChanged = true;
        }

        printStatus();
    }

    virtual void mouseS_callback(double xpos, double ypos)
    {
        printf("scroll: %f\n", ypos);
        cameraZoom(*currCamera, -(ypos));
        cameraChanged = true;

        printStatus();
    }

    int currIndex, totalCameras;
    GLFWwindow* mWindow;
    InputCamera*& currCamera; // reference to original pointer in main
    std::vector<glm::vec3>* imGridVertices;
    std::vector<glm::ivec3>* imGridTriangles;
    bool cameraChanged, polygonMode = false, showWeights = false, justDepth = false;
    std::map<float, int> dists; // distance, index
    int k = 4;

private:
    const std::vector<InputCamera>* cameras;
    double mouseX, mouseY;
    bool dragging = false;

    static void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods)
    {
        MyWindow* obj = reinterpret_cast<MyWindow *>(glfwGetWindowUserPointer(window));
        obj->key_callback(key, scancode, action, mods);
    }

    static void mouseB_callback(GLFWwindow* window, int button, int action, int mods)
    {
        MyWindow* obj = reinterpret_cast<MyWindow *>(glfwGetWindowUserPointer(window));
        obj->mouse_callback(button, action, mods);
    }

    static void mouseC_callback(GLFWwindow* window, double xpos, double ypos)
    {
        MyWindow* obj = reinterpret_cast<MyWindow *>(glfwGetWindowUserPointer(window));
        obj->mouseC_callback(xpos, ypos);
    }

    static void mouseS_callback(GLFWwindow* window, double xpos, double ypos)
    {
        MyWindow* obj = reinterpret_cast<MyWindow *>(glfwGetWindowUserPointer(window));
        obj->mouseS_callback(xpos, ypos);
    }

    void printStatus()
    {
        if (cameraChanged)
        {
            // for (auto el : (*imGridVertices))
            // {
            //     // auto check = currCamera[0]->perspective * glm::vec4(el[0], el[1], el[2], 1.0f);
            //     // printf("tex coords: (%f, %f)\n", el[3], el[4]);
            //     // printf("clip vertex: (%f, %f, %f)\n", check[0] / check[3], check[1] / check[3], check[2] / check[3]);
            // }
            // printf("Closest Cameras: %d:%.3f, %d:%.3f, %d:%.3f\n", dists[0].second, dists[0].first, dists[1].second, dists[1].first, dists[2].second, dists[2].first);
            cameraChanged = false;
        }
    }
};