#include "window.h"
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <iostream>
//#include "inputs/input_handler.h"

namespace FikaEngine
{
    bool Window::create(int width, int height, const char* title)
    {
        this->width = width;
        this->height = height;

        if (!glfwInit()) return false;

        //glfwWindowHint(GLFW_VERSION_MAJOR, 3);
        //glfwWindowHint(GLFW_VERSION_MINOR, 5);
        //glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

        handle = glfwCreateWindow(width, height, title, nullptr, nullptr);
        if (!handle) {
            glfwTerminate();
            return false;
        }

        glfwMakeContextCurrent(handle);

        if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
            std::cout << "Failed to initialize GLAD\n";
            return false;
        }

        // Enable vsync (prevents tearing)
        glfwSwapInterval(1);

        glfwSetWindowUserPointer(handle, this);
        //Input::InputHandler::init(handle);

        glfwSetWindowSizeCallback(handle, Window::windowSizeCallback);

        return true;
    }

    void Window::windowSizeCallback(GLFWwindow* window, int width, int height)
    {
        auto* self = static_cast<Window*>(glfwGetWindowUserPointer(window));
        if (self)
            self->onSetWindowSize(width, height);
    }

    void Window::onSetWindowSize(int width, int height)
    {
        this->width = width;
        this->height = height;

        glViewport(0, 0, width, height);
    }

    void Window::poll()
    {
        glfwPollEvents();
        //glfwSetKeyCallback(handle, Input::InputHandler::onGLKeyCallback);
    }

    void Window::swap()
    {
        glfwSwapBuffers(handle);
    }

    bool Window::shouldClose() const
    {
        if (destroyed)
        {
            return true;
        }

        return glfwWindowShouldClose(handle);
    }

    void Window::destroy()
    {
        glfwDestroyWindow(handle);
        glfwTerminate();
        destroyed = true;
    }
} // namespace FikaEngine
