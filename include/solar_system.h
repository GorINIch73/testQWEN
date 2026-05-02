#pragma once

#include <string>
#include <vector>
#include <chrono>
#include <glm/glm.hpp>

struct CelestialBody {
    std::string name;
    float distanceFromSun;        // AU (Astronomical Units)
    float orbitalPeriod;          // Earth years
    float rotationPeriod;         // Earth days
    float radius;                 // km (scaled for visualization)
    glm::vec3 color;
    float inclination;            // Orbital inclination in degrees
    float eccentricity;           // Orbital eccentricity
    float currentAngle;           // Current orbital angle
    float rotationAngle;          // Current rotation angle
    bool isDwarfPlanet;
    bool isAsteroid;
    std::vector<CelestialBody> moons;
};

class Camera {
public:
    Camera();
    
    void update(float deltaTime);
    void processKeyboard(int key, bool pressed);
    void processMouse(double xpos, double ypos);
    void processScroll(double yoffset);
    
    glm::mat4 getViewMatrix() const;
    glm::mat4 getProjectionMatrix() const;
    
    void setTarget(const glm::vec3& target);
    glm::vec3 getPosition() const { return position; }
    
private:
    glm::vec3 position;
    glm::vec3 front;
    glm::vec3 up;
    glm::vec3 right;
    glm::vec3 worldUp;
    
    float yaw;
    float pitch;
    float movementSpeed;
    float mouseSensitivity;
    float zoom;
    
    glm::vec3 target;
    bool followMode;
};

class SolarSystem {
public:
    SolarSystem();
    
    void update(float deltaTime);
    void syncWithRealTime();
    
    const std::vector<CelestialBody>& getBodies() const { return bodies; }
    const std::vector<glm::vec3>& getAsteroidBelt() const { return asteroidBelt; }
    const std::vector<glm::vec3>& getKuiperBelt() const { return kuiperBelt; }
    
    // Earth's magnetic field visualization points
    const std::vector<glm::vec3>& getMagneticFieldLines() const { return magneticFieldLines; }
    
    void setTimeScale(float scale) { timeScale = scale; }
    float getTimeScale() const { return timeScale; }
    
    void togglePause() { paused = !paused; }
    bool isPaused() const { return paused; }
    
private:
    std::vector<CelestialBody> bodies;
    std::vector<glm::vec3> asteroidBelt;
    std::vector<glm::vec3> kuiperBelt;
    std::vector<glm::vec3> magneticFieldLines;
    
    float timeScale;
    bool paused;
    
    std::chrono::system_clock::time_point lastSyncTime;
    
    void generateAsteroidBelts();
    void generateMagneticField();
    glm::vec3 calculatePosition(const CelestialBody& body, float time) const;
};

class Renderer {
public:
    Renderer();
    ~Renderer();
    
    bool initialize();
    void shutdown();
    
    void beginFrame();
    void endFrame();
    
    void renderSolarSystem(const SolarSystem& system, const Camera& camera);
    void renderUI(SolarSystem& system, Camera& camera);
    
    int getWidth() const { return width; }
    int getHeight() const { return height; }
    
private:
    int width;
    int height;
    
    unsigned int sunVAO;
    unsigned int sunVBO;
    unsigned int planetVAO;
    unsigned int planetVBO;
    unsigned int lineVAO;
    unsigned int lineVBO;
    
    unsigned int createSphere(float radius, int segments, int rings);
    void drawSphere(unsigned int vao, const glm::vec3& color, const glm::mat4& model);
    void drawLines(const std::vector<glm::vec3>& points, const glm::vec3& color, const glm::mat4& viewProj);
    
    glm::mat4 createModelMatrix(const glm::vec3& position, float rotation, float radius);
};

// Utility functions
namespace Utils {
    float degToRad(float degrees);
    float radToDeg(float radians);
    glm::vec3 hsvToRgb(float h, float s, float v);
}
