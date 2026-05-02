#include "solar_system.h"
#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/constants.hpp>
#include <vector>
#include <cmath>

// Vertex shader source
static const char* vertexShaderSource = R"(
#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

out vec3 FragPos;
out vec3 Normal;
out vec3 Color;

void main() {
    FragPos = vec3(model * vec4(aPos, 1.0));
    Normal = mat3(transpose(inverse(model))) * aNormal;
    gl_Position = projection * view * vec4(FragPos, 1.0);
}
)";

// Fragment shader source for planets
static const char* fragmentShaderSource = R"(
#version 330 core
in vec3 FragPos;
in vec3 Normal;
in vec3 Color;

out vec4 FragColor;

uniform vec3 lightPos;
uniform vec3 viewPos;

void main() {
    // Ambient
    float ambientStrength = 0.1;
    vec3 ambient = ambientStrength * Color;
    
    // Diffuse
    vec3 norm = normalize(Normal);
    vec3 lightDir = normalize(lightPos - FragPos);
    float diff = max(dot(norm, lightDir), 0.0);
    vec3 diffuse = diff * Color;
    
    // Specular
    float specularStrength = 0.3;
    vec3 viewDir = normalize(viewPos - FragPos);
    vec3 reflectDir = reflect(-lightDir, norm);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), 32);
    vec3 specular = specularStrength * vec3(1.0) * spec;
    
    vec3 result = ambient + diffuse + specular;
    FragColor = vec4(result, 1.0);
}
)";

// Fragment shader for sun (emissive)
static const char* sunFragmentShaderSource = R"(
#version 330 core
in vec3 Color;
out vec4 FragColor;

void main() {
    FragColor = vec4(Color, 1.0);
}
)";

// Line shader
static const char* lineVertexShaderSource = R"(
#version 330 core
layout (location = 0) in vec3 aPos;

uniform mat4 view;
uniform mat4 projection;

void main() {
    gl_Position = projection * view * vec4(aPos, 1.0);
}
)";

static const char* lineFragmentShaderSource = R"(
#version 330 core
uniform vec3 color;
out vec4 FragColor;

void main() {
    FragColor = vec4(color, 1.0);
}
)";

Renderer::Renderer() 
    : width(1280)
    , height(720)
    , sunVAO(0)
    , sunVBO(0)
    , planetVAO(0)
    , planetVBO(0)
    , lineVAO(0)
    , lineVBO(0)
{
}

Renderer::~Renderer() {
    shutdown();
}

unsigned int compileShader(unsigned int type, const char* source) {
    unsigned int shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);
    
    int success;
    char infoLog[512];
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        glGetShaderInfoLog(shader, 512, nullptr, infoLog);
        printf("Shader compilation error: %s\n", infoLog);
    }
    return shader;
}

bool Renderer::initialize() {
    // Initialize ImGui
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    
    ImGui::StyleColorsDark();
    ImGui_ImplGlfw_InitForOpenGL(nullptr, true);
    ImGui_ImplOpenGL3_Init("#version 330");
    
    // Compile shaders
    unsigned int planetVertexShader = compileShader(GL_VERTEX_SHADER, vertexShaderSource);
    unsigned int planetFragmentShader = compileShader(GL_FRAGMENT_SHADER, fragmentShaderSource);
    unsigned int sunFragmentShader = compileShader(GL_FRAGMENT_SHADER, sunFragmentShaderSource);
    unsigned int lineVertexShader = compileShader(GL_VERTEX_SHADER, lineVertexShaderSource);
    unsigned int lineFragmentShader = compileShader(GL_FRAGMENT_SHADER, lineFragmentShaderSource);
    
    // Create planet shader program
    unsigned int planetProgram = glCreateProgram();
    glAttachShader(planetProgram, planetVertexShader);
    glAttachShader(planetProgram, planetFragmentShader);
    glLinkProgram(planetProgram);
    
    // Create sun shader program
    unsigned int sunProgram = glCreateProgram();
    glAttachShader(sunProgram, planetVertexShader);
    glAttachShader(sunProgram, sunFragmentShader);
    glLinkProgram(sunProgram);
    
    // Create line shader program
    unsigned int lineProgram = glCreateProgram();
    glAttachShader(lineProgram, lineVertexShader);
    glAttachShader(lineProgram, lineFragmentShader);
    glLinkProgram(lineProgram);
    
    // Generate sphere geometry
    planetVAO = createSphere(1.0f, 32, 24);
    sunVAO = createSphere(1.0f, 32, 24);
    
    // Create line VAO
    glGenVertexArrays(1, &lineVAO);
    glGenBuffers(1, &lineVBO);
    
    glBindVertexArray(lineVAO);
    glBindBuffer(GL_ARRAY_BUFFER, lineVBO);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    
    glDeleteShader(planetVertexShader);
    glDeleteShader(planetFragmentShader);
    glDeleteShader(sunFragmentShader);
    glDeleteShader(lineVertexShader);
    glDeleteShader(lineFragmentShader);
    
    glEnable(GL_DEPTH_TEST);
    
    return true;
}

void Renderer::shutdown() {
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    
    if (sunVAO) glDeleteVertexArrays(1, &sunVAO);
    if (sunVBO) glDeleteBuffers(1, &sunVBO);
    if (planetVAO) glDeleteVertexArrays(1, &planetVAO);
    if (planetVBO) glDeleteBuffers(1, &planetVBO);
    if (lineVAO) glDeleteVertexArrays(1, &lineVAO);
    if (lineVBO) glDeleteBuffers(1, &lineVBO);
}

unsigned int Renderer::createSphere(float radius, int segments, int rings) {
    std::vector<float> vertices;
    std::vector<unsigned int> indices;
    
    for (int i = 0; i <= rings; ++i) {
        float theta = i * glm::pi<float>() / rings;
        float sinTheta = sin(theta);
        float cosTheta = cos(theta);
        
        for (int j = 0; j <= segments; ++j) {
            float phi = j * 2.0f * glm::pi<float>() / segments;
            float sinPhi = sin(phi);
            float cosPhi = cos(phi);
            
            float x = cosPhi * sinTheta;
            float y = cosTheta;
            float z = sinPhi * sinTheta;
            
            float u = (float)j / segments;
            float v = (float)i / rings;
            
            vertices.push_back(radius * x);
            vertices.push_back(radius * y);
            vertices.push_back(radius * z);
            vertices.push_back(x); // normal x
            vertices.push_back(y); // normal y
            vertices.push_back(z); // normal z
        }
    }
    
    for (int i = 0; i < rings; ++i) {
        for (int j = 0; j < segments; ++j) {
            int first = i * (segments + 1) + j;
            int second = first + segments + 1;
            
            indices.push_back(first);
            indices.push_back(second);
            indices.push_back(first + 1);
            
            indices.push_back(second);
            indices.push_back(second + 1);
            indices.push_back(first + 1);
        }
    }
    
    unsigned int VAO, VBO, EBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);
    
    glBindVertexArray(VAO);
    
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);
    
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);
    
    // Position attribute
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    
    // Normal attribute
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    
    glBindVertexArray(0);
    
    return VAO;
}

void Renderer::beginFrame() {
    glfwGetFramebufferSize(glfwGetCurrentContext(), &width, &height);
    glViewport(0, 0, width, height);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
}

void Renderer::endFrame() {
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

glm::mat4 Renderer::createModelMatrix(const glm::vec3& position, float rotation, float radius) {
    glm::mat4 model = glm::mat4(1.0f);
    model = glm::translate(model, position);
    model = glm::rotate(model, rotation, glm::vec3(0.0f, 1.0f, 0.0f));
    model = glm::scale(model, glm::vec3(radius));
    return model;
}

void Renderer::drawSphere(unsigned int vao, const glm::vec3& color, const glm::mat4& model) {
    // This is a simplified version - in a real implementation you'd use a proper shader program
    glBindVertexArray(vao);
    glDrawElements(GL_TRIANGLES, 32 * 24 * 6, GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
}

void Renderer::drawLines(const std::vector<glm::vec3>& points, const glm::vec3& color, const glm::mat4& viewProj) {
    glBindVertexArray(lineVAO);
    glBufferData(GL_ARRAY_BUFFER, points.size() * sizeof(glm::vec3), points.data(), GL_DYNAMIC_DRAW);
    glDrawArrays(GL_LINE_STRIP, 0, points.size());
    glBindVertexArray(0);
}

void Renderer::renderSolarSystem(const SolarSystem& system, const Camera& camera) {
    glm::mat4 view = camera.getViewMatrix();
    glm::mat4 projection = camera.getProjectionMatrix();
    glm::vec3 lightPos(0.0f, 0.0f, 0.0f);
    glm::vec3 viewPos = camera.getPosition();
    
    const auto& bodies = system.getBodies();
    
    // Render Sun
    glm::mat4 sunModel = glm::scale(glm::mat4(1.0f), glm::vec3(bodies[0].radius));
    drawSphere(sunVAO, bodies[0].color, sunModel);
    
    // Render planets
    for (size_t i = 1; i < bodies.size(); ++i) {
        const auto& body = bodies[i];
        glm::vec3 pos = system.calculatePosition(body, 0);
        
        glm::mat4 model = createModelMatrix(pos, body.rotationAngle, body.radius);
        drawSphere(planetVAO, body.color, model);
        
        // Render moons
        for (const auto& moon : body.moons) {
            glm::vec3 moonPos = pos + system.calculatePosition(moon, 0);
            glm::mat4 moonModel = createModelMatrix(moonPos, moon.rotationAngle, moon.radius);
            drawSphere(planetVAO, moon.color, moonModel);
        }
    }
    
    // Render asteroid belts as points
    const auto& asteroidBelt = system.getAsteroidBelt();
    const auto& kuiperBelt = system.getKuiperBelt();
    
    // Render Earth's magnetic field
    const auto& magneticField = system.getMagneticFieldLines();
    if (!magneticField.empty()) {
        // Find Earth's position
        glm::vec3 earthPos = system.calculatePosition(bodies[2], 0); // Earth is index 2
        
        glm::mat4 modelViewProj = projection * view;
        drawLines(magneticField, glm::vec3(0.0f, 0.5f, 1.0f), modelViewProj);
    }
}

void Renderer::renderUI(SolarSystem& system, Camera& camera) {
    ImGui::Begin("Solar System Controls");
    
    ImGui::Text("Time Scale: %.1f", system.getTimeScale());
    if (ImGui::SliderFloat("##TimeScale", &system.getTimeScale(), 0.0f, 1000000.0f)) {
        // Time scale updated
    }
    
    if (ImGui::Button(system.isPaused() ? "Resume" : "Pause")) {
        system.togglePause();
    }
    
    ImGui::SameLine();
    if (ImGui::Button("Sync with Real Time")) {
        system.syncWithRealTime();
    }
    
    ImGui::Separator();
    
    const auto& bodies = system.getBodies();
    ImGui::Text("Celestial Bodies: %zu", bodies.size());
    
    if (ImGui::CollapsingHeader("Planets")) {
        for (size_t i = 1; i < bodies.size(); ++i) {
            const auto& body = bodies[i];
            ImGui::BulletText("%s%s%s", 
                body.isDwarfPlanet ? "[Dwarf] " : "",
                body.isAsteroid ? "[Asteroid] " : "",
                body.name.c_str());
            
            if (ImGui::IsItemClicked()) {
                glm::vec3 pos = system.calculatePosition(body, 0);
                camera.setTarget(pos);
            }
            
            if (!body.moons.empty()) {
                ImGui::Indent();
                for (const auto& moon : body.moons) {
                    ImGui::BulletText("%s", moon.name.c_str());
                }
                ImGui::Unindent();
            }
        }
    }
    
    ImGui::Separator();
    ImGui::Text("Controls:");
    ImGui::BulletText("W/S - Move forward/backward");
    ImGui::BulletText("A/D - Strafe left/right");
    ImGui::BulletText("Space/Shift - Move up/down");
    ImGui::BulletText("Mouse - Look around");
    ImGui::BulletText("Scroll - Zoom");
    ImGui::BulletText("Click on planet name to follow");
    
    ImGui::End();
    
    ImGui::Begin("Info");
    ImGui::Text("FPS: %.1f", ImGui::GetIO().Framerate);
    
    auto now = std::chrono::system_clock::now();
    auto today = std::chrono::system_clock::to_time_t(now);
    struct tm* tm_info = localtime(&today);
    char buffer[80];
    strftime(buffer, 80, "%Y-%m-%d %H:%M:%S", tm_info);
    ImGui::Text("Real Time: %s", buffer);
    
    ImGui::End();
}
