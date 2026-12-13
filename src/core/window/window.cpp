#include "window.hpp"
#include <GLFW/glfw3.h>
#include <cstdio>
#include <stdexcept>

#include "core/engine_settings.hpp"
#include "core/project_settings.hpp"

Window::Window(const WindowSettings &settings)
        : m_callbackContext{.window = this, .inputSystem = nullptr},
          m_width(settings.width),
          m_height(settings.height) {
        if (!glfwInit())
                throw std::runtime_error("Failed to initialize GLFW");

        glfwSetErrorCallback([](const int code, const char *desc) {
                fprintf(stderr, "GLFW error %d: %s\n", code, desc);
        });

        GLFWmonitor *monitor = nullptr;
        int borderlessX = 0;
        int borderlessY = 0;
        if (settings.displayMode == WindowDisplayMode::Fullscreen) {
                monitor = glfwGetPrimaryMonitor();
                const GLFWvidmode *mode = monitor == nullptr ? nullptr : glfwGetVideoMode(monitor);
                if (mode == nullptr) {
                        glfwTerminate();
                        throw std::runtime_error("Could not determine the primary monitor's video mode");
                }
                m_width = mode->width;
                m_height = mode->height;

                glfwWindowHint(GLFW_REFRESH_RATE, mode->refreshRate);
        } else if (settings.displayMode == WindowDisplayMode::Borderless) {
                GLFWmonitor *primaryMonitor = glfwGetPrimaryMonitor();
                const GLFWvidmode *mode = primaryMonitor == nullptr ? nullptr : glfwGetVideoMode(primaryMonitor);
                if (mode == nullptr) {
                        glfwTerminate();
                        throw std::runtime_error("Could not determine the primary monitor's video mode");
                }

                m_width = mode->width;
                m_height = mode->height;
                glfwGetMonitorPos(primaryMonitor, &borderlessX, &borderlessY);
                glfwWindowHint(GLFW_DECORATED, GLFW_FALSE);
        } else if (settings.displayMode == WindowDisplayMode::Windowed) {
                if (settings.width <= 0 || settings.height <= 0) {
                        glfwTerminate();
                        throw std::runtime_error("Windowed resolution width and height must be greater than zero");
                }
                m_width = settings.width;
                m_height = settings.height;
        }

        glfwWindowHint(GLFW_SAMPLES, settings.msaaSamples);
        glfwWindowHint(
                GLFW_MAXIMIZED,
                settings.displayMode == WindowDisplayMode::Maximized ? GLFW_TRUE : GLFW_FALSE
        );

        this->m_handle = glfwCreateWindow(m_width, m_height, settings.title, monitor, nullptr);

        if (!this->m_handle) {
                glfwTerminate();
                throw std::runtime_error("Failed to initialize window");
        }

        glfwMakeContextCurrent(this->m_handle);

        if (settings.displayMode == WindowDisplayMode::Maximized) {
                glfwMaximizeWindow(this->m_handle);
        } else if (settings.displayMode == WindowDisplayMode::Borderless) {
                glfwSetWindowPos(this->m_handle, borderlessX, borderlessY);
        }

        if (!gladLoadGL())
                throw std::runtime_error("Failed to init glad");

        if (settings.msaaSamples > 0) {
                glEnable(GL_MULTISAMPLE);
        }

        glfwGetWindowSize(this->m_handle, &m_width, &m_height);
        updateFramebuffer();

        glEnable(GL_DEPTH_TEST);

        // V-Sync
        const bool vsync = EngineSettings::get<bool>("eng/window.vsync")
                        .value_or(settings.vsync == VSync::VSyncEnabled);

        glfwSwapInterval(vsync ? 1 : 0);
        // Window resize handling
        glfwSetWindowUserPointer(this->m_handle, &m_callbackContext);
        glfwSetFramebufferSizeCallback(this->m_handle, Window::framebufferSizeCallback);
}

Window::~Window() {
        if (this->m_handle) {
                glfwSetWindowUserPointer(this->m_handle, nullptr);
                glfwDestroyWindow(this->m_handle);
                this->m_handle = nullptr;
        }

        glfwTerminate();
}

void Window::update() {
        glfwPollEvents();
        glfwGetWindowSize(this->m_handle, &m_width, &m_height);
        updateFramebuffer();
}

void Window::updateFramebuffer() {
        glfwGetFramebufferSize(this->m_handle, &m_framebufferWidth, &m_framebufferHeight);
        glViewport(0, 0, m_framebufferWidth, m_framebufferHeight);
}

void Window::framebufferSizeCallback(GLFWwindow *window, int width, int height) {
        const auto *context = static_cast<WindowCallbackContext *>(glfwGetWindowUserPointer(window));
        if (!context || !context->window)
                return;

        context->window->windowResize(width, height);
}

void Window::windowResize(int width, int height) {
        this->m_width = width;
        this->m_height = height;

        glViewport(0, 0, width, height);
}

// Displays current frame
void Window::present() const {
        glfwSwapBuffers(this->m_handle);
}

bool Window::shouldClose() const {
        return glfwWindowShouldClose(this->m_handle);
}

GLFWwindow *Window::getHandle() const {
        return this->m_handle;
}

int Window::getWidth() const {
        return this->m_width;
}

int Window::getHeight() const {
        return this->m_height;
}

float Window::getAspect() const {
        if (m_framebufferWidth <= 0 || m_framebufferHeight <= 0)
                return 1.0f;

        return static_cast<float>(m_framebufferWidth) / static_cast<float>(m_framebufferHeight);
}