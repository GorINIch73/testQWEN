#include "solar_system.h"
#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"
#include <iostream>

// Callback for window size changes
void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    glViewport(0, 0, width, height);
}

// Callback for keyboard input
void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    if (action == GLFW_PRESS || action == GLFW_REPEAT) {
        // Pass key to camera
        extern Camera g_camera;
        g_camera.processKeyboard(key, true);
        
        // Toggle pause with P key
        if (key == GLFW_KEY_P && action == GLFW_PRESS) {
            extern SolarSystem g_solarSystem;
            g_solarSystem.togglePause();
        }
        
        // Reset camera with R key
        if (key == GLFW_KEY_R && action == GLFW_PRESS) {
            extern Camera g_camera;
            g_camera = Camera();
        }
    }
    
    if (action == GLFW_RELEASE) {
        extern Camera g_camera;
        g_camera.processKeyboard(key, false);
    }
}

// Callback for mouse movement
void mouse_callback(GLFWwindow* window, double xpos, double ypos) {
    extern Camera g_camera;
    g_camera.processMouse(xpos, ypos);
}

// Callback for scroll input
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset) {
    extern Camera g_camera;
    g_camera.processScroll(yoffset);
}

// Global objects
Camera g_camera;
SolarSystem g_solarSystem;
Renderer g_renderer;

int main(int argc, char* argv[]) {
    // Initialize GLFW
    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW" << std::endl;
        return -1;
    }
    
    // Configure GLFW
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif
    
    // Create window
    GLFWwindow* window = glfwCreateWindow(1280, 720, "Solar System Simulation", nullptr, nullptr);
    if (!window) {
        std::cerr << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }
    
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetKeyCallback(window, key_callback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetScrollCallback(window, scroll_callback);
    
    // Capture mouse
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    
    // Initialize GLAD
    if (!gladLoadGL(glfwGetProcAddress)) {
        std::cerr << "Failed to initialize GLAD" << std::endl;
        return -1;
    }
    
    // Initialize renderer
    if (!g_renderer.initialize()) {
        std::cerr << "Failed to initialize renderer" << std::endl;
        return -1;
    }
    
    // Sync solar system with real time
    g_solarSystem.syncWithRealTime();
    
    // Main loop
    double lastFrameTime = glfwGetTime();
    
    while (!glfwWindowShouldClose(window)) {
        double currentFrameTime = glfwGetTime();
        float deltaTime = (float)(currentFrameTime - lastFrameTime);
        lastFrameTime = currentFrameTime;
        
        // Update
        g_camera.update(deltaTime);
        g_solarSystem.update(deltaTime);
        
        // Render
        g_renderer.beginFrame();
        g_renderer.renderSolarSystem(g_solarSystem, g_camera);
        g_renderer.renderUI(g_solarSystem, g_camera);
        g_renderer.endFrame();
        
        glfwSwapBuffers(window);
        glfwPollEvents();
    }
    
    // Cleanup
    g_renderer.shutdown();
    glfwDestroyWindow(window);
    glfwTerminate();
    
    return 0;
}
