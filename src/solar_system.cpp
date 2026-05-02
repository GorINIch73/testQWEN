#include "solar_system.h"
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/constants.hpp>
#include <cmath>
#include <random>
#include <algorithm>

namespace Utils {
    float degToRad(float degrees) {
        return degrees * glm::pi<float>() / 180.0f;
    }
    
    float radToDeg(float radians) {
        return radians * 180.0f / glm::pi<float>();
    }
    
    glm::vec3 hsvToRgb(float h, float s, float v) {
        int i = (int)(h * 6);
        float f = h * 6 - i;
        float p = v * (1 - s);
        float q = v * (1 - f * s);
        float t = v * (1 - (1 - f) * s);
        
        switch(i % 6) {
            case 0: return glm::vec3(v, t, p);
            case 1: return glm::vec3(q, v, p);
            case 2: return glm::vec3(p, v, t);
            case 3: return glm::vec3(p, q, v);
            case 4: return glm::vec3(t, p, v);
            case 5: return glm::vec3(v, p, q);
        }
        return glm::vec3(0);
    }
}

// Camera implementation
Camera::Camera() 
    : position(0.0f, 10.0f, 20.0f)
    , front(0.0f, 0.0f, -1.0f)
    , up(0.0f, 1.0f, 0.0f)
    , worldUp(0.0f, 1.0f, 0.0f)
    , yaw(-90.0f)
    , pitch(0.0f)
    , movementSpeed(5.0f)
    , mouseSensitivity(0.1f)
    , zoom(45.0f)
    , target(0.0f, 0.0f, 0.0f)
    , followMode(false)
{
    right = glm::normalize(glm::cross(front, up));
}

void Camera::update(float deltaTime) {
    if (followMode) {
        glm::vec3 desiredPos = target + glm::vec3(0.0f, 5.0f, 10.0f);
        position = position + (desiredPos - position) * 0.1f;
        front = glm::normalize(target - position);
        right = glm::normalize(glm::cross(front, worldUp));
        up = glm::normalize(glm::cross(right, front));
    }
}

void Camera::processKeyboard(int key, bool pressed) {
    if (!pressed || followMode) return;
    
    float velocity = movementSpeed * 0.016f;
    
    switch(key) {
        case 87: // W
            position += front * velocity;
            break;
        case 83: // S
            position -= front * velocity;
            break;
        case 65: // A
            position -= right * velocity;
            break;
        case 68: // D
            position += right * velocity;
            break;
        case 32: // Space
            position += worldUp * velocity;
            break;
        case 341: // Left Shift
            position -= worldUp * velocity;
            break;
    }
}

void Camera::processMouse(double xpos, double ypos) {
    if (followMode) return;
    
    static double lastX = xpos;
    static double lastY = ypos;
    static bool firstMouse = true;
    
    if (firstMouse) {
        lastX = xpos;
        lastY = ypos;
        firstMouse = false;
    }
    
    float xoffset = (float)(xpos - lastX);
    float yoffset = (float)(lastY - ypos);
    
    lastX = xpos;
    lastY = ypos;
    
    xoffset *= mouseSensitivity;
    yoffset *= mouseSensitivity;
    
    yaw += xoffset;
    pitch += yoffset;
    
    if (pitch > 89.0f) pitch = 89.0f;
    if (pitch < -89.0f) pitch = -89.0f;
    
    front.x = cos(Utils::degToRad(yaw)) * cos(Utils::degToRad(pitch));
    front.y = sin(Utils::degToRad(pitch));
    front.z = sin(Utils::degToRad(yaw)) * cos(Utils::degToRad(pitch));
    front = glm::normalize(front);
    
    right = glm::normalize(glm::cross(front, worldUp));
    up = glm::normalize(glm::cross(right, front));
}

void Camera::processScroll(double yoffset) {
    zoom -= (float)yoffset;
    if (zoom < 1.0f) zoom = 1.0f;
    if (zoom > 90.0f) zoom = 90.0f;
}

glm::mat4 Camera::getViewMatrix() const {
    if (followMode) {
        return glm::lookAt(position, target, up);
    }
    return glm::lookAt(position, position + front, up);
}

glm::mat4 Camera::getProjectionMatrix() const {
    return glm::perspective(Utils::degToRad(zoom), 1.777f, 0.1f, 1000.0f);
}

void Camera::setTarget(const glm::vec3& newTarget) {
    target = newTarget;
    followMode = true;
}

// SolarSystem implementation
SolarSystem::SolarSystem() 
    : timeScale(1.0f)
    , paused(false)
{
    // Initialize planets with approximate real data (scaled for visualization)
    // Distance in AU, periods in Earth years/days, radius scaled
    
    // Sun
    CelestialBody sun;
    sun.name = "Sun";
    sun.distanceFromSun = 0.0f;
    sun.orbitalPeriod = 0.0f;
    sun.rotationPeriod = 25.0f;
    sun.radius = 2.0f;
    sun.color = glm::vec3(1.0f, 0.9f, 0.5f);
    sun.inclination = 0.0f;
    sun.eccentricity = 0.0f;
    sun.currentAngle = 0.0f;
    sun.rotationAngle = 0.0f;
    sun.isDwarfPlanet = false;
    sun.isAsteroid = false;
    bodies.push_back(sun);
    
    // Mercury
    CelestialBody mercury;
    mercury.name = "Mercury";
    mercury.distanceFromSun = 0.39f;
    mercury.orbitalPeriod = 0.24f;
    mercury.rotationPeriod = 58.6f;
    mercury.radius = 0.4f;
    mercury.color = glm::vec3(0.7f, 0.7f, 0.7f);
    mercury.inclination = 7.0f;
    mercury.eccentricity = 0.206f;
    mercury.currentAngle = 0.0f;
    mercury.rotationAngle = 0.0f;
    mercury.isDwarfPlanet = false;
    mercury.isAsteroid = false;
    bodies.push_back(mercury);
    
    // Venus
    CelestialBody venus;
    venus.name = "Venus";
    venus.distanceFromSun = 0.72f;
    venus.orbitalPeriod = 0.62f;
    venus.rotationPeriod = -243.0f; // Retrograde rotation
    venus.radius = 0.9f;
    venus.color = glm::vec3(0.9f, 0.7f, 0.5f);
    venus.inclination = 3.4f;
    venus.eccentricity = 0.007f;
    venus.currentAngle = 0.0f;
    venus.rotationAngle = 0.0f;
    venus.isDwarfPlanet = false;
    venus.isAsteroid = false;
    bodies.push_back(venus);
    
    // Earth
    CelestialBody earth;
    earth.name = "Earth";
    earth.distanceFromSun = 1.0f;
    earth.orbitalPeriod = 1.0f;
    earth.rotationPeriod = 1.0f;
    earth.radius = 1.0f;
    earth.color = glm::vec3(0.2f, 0.6f, 1.0f);
    earth.inclination = 0.0f;
    earth.eccentricity = 0.017f;
    earth.currentAngle = 0.0f;
    earth.rotationAngle = 0.0f;
    earth.isDwarfPlanet = false;
    earth.isAsteroid = false;
    
    // Moon
    CelestialBody moon;
    moon.name = "Moon";
    moon.distanceFromSun = 0.00257f; // Distance from Earth in AU
    moon.orbitalPeriod = 0.0748f; // 27.3 days in years
    moon.rotationPeriod = 27.3f;
    moon.radius = 0.27f;
    moon.color = glm::vec3(0.8f, 0.8f, 0.8f);
    moon.inclination = 5.1f;
    moon.eccentricity = 0.055f;
    moon.currentAngle = 0.0f;
    moon.rotationAngle = 0.0f;
    moon.isDwarfPlanet = false;
    moon.isAsteroid = false;
    earth.moons.push_back(moon);
    
    bodies.push_back(earth);
    
    // Mars
    CelestialBody mars;
    mars.name = "Mars";
    mars.distanceFromSun = 1.52f;
    mars.orbitalPeriod = 1.88f;
    mars.rotationPeriod = 1.03f;
    mars.radius = 0.53f;
    mars.color = glm::vec3(1.0f, 0.4f, 0.2f);
    mars.inclination = 1.9f;
    mars.eccentricity = 0.094f;
    mars.currentAngle = 0.0f;
    mars.rotationAngle = 0.0f;
    mars.isDwarfPlanet = false;
    mars.isAsteroid = false;
    
    // Phobos
    CelestialBody phobos;
    phobos.name = "Phobos";
    phobos.distanceFromSun = 0.00006f;
    phobos.orbitalPeriod = 0.00021f;
    phobos.rotationPeriod = 0.32f;
    phobos.radius = 0.08f;
    phobos.color = glm::vec3(0.6f, 0.5f, 0.4f);
    phobos.inclination = 1.1f;
    phobos.eccentricity = 0.015f;
    phobos.currentAngle = 0.0f;
    phobos.rotationAngle = 0.0f;
    phobos.isDwarfPlanet = false;
    phobos.isAsteroid = false;
    mars.moons.push_back(phobos);
    
    // Deimos
    CelestialBody deimos;
    deimos.name = "Deimos";
    deimos.distanceFromSun = 0.00016f;
    deimos.orbitalPeriod = 0.00082f;
    deimos.rotationPeriod = 1.26f;
    deimos.radius = 0.04f;
    deimos.color = glm::vec3(0.6f, 0.5f, 0.4f);
    deimos.inclination = 0.9f;
    deimos.eccentricity = 0.0003f;
    deimos.currentAngle = 0.0f;
    deimos.rotationAngle = 0.0f;
    deimos.isDwarfPlanet = false;
    deimos.isAsteroid = false;
    mars.moons.push_back(deimos);
    
    bodies.push_back(mars);
    
    // Jupiter
    CelestialBody jupiter;
    jupiter.name = "Jupiter";
    jupiter.distanceFromSun = 5.2f;
    jupiter.orbitalPeriod = 11.86f;
    jupiter.rotationPeriod = 0.41f;
    jupiter.radius = 3.5f;
    jupiter.color = glm::vec3(0.8f, 0.7f, 0.6f);
    jupiter.inclination = 1.3f;
    jupiter.eccentricity = 0.049f;
    jupiter.currentAngle = 0.0f;
    jupiter.rotationAngle = 0.0f;
    jupiter.isDwarfPlanet = false;
    jupiter.isAsteroid = false;
    
    // Ganymede
    CelestialBody ganymede;
    ganymede.name = "Ganymede";
    ganymede.distanceFromSun = 0.0072f;
    ganymede.orbitalPeriod = 0.0196f;
    ganymede.rotationPeriod = 7.15f;
    ganymede.radius = 0.4f;
    ganymede.color = glm::vec3(0.7f, 0.6f, 0.5f);
    ganymede.inclination = 0.2f;
    ganymede.eccentricity = 0.001f;
    ganymede.currentAngle = 0.0f;
    ganymede.rotationAngle = 0.0f;
    ganymede.isDwarfPlanet = false;
    ganymede.isAsteroid = false;
    jupiter.moons.push_back(ganymede);
    
    // Callisto
    CelestialBody callisto;
    callisto.name = "Callisto";
    callisto.distanceFromSun = 0.0126f;
    callisto.orbitalPeriod = 0.0457f;
    callisto.rotationPeriod = 16.69f;
    callisto.radius = 0.37f;
    callisto.color = glm::vec3(0.6f, 0.5f, 0.4f);
    callisto.inclination = 0.2f;
    callisto.eccentricity = 0.007f;
    callisto.currentAngle = 0.0f;
    callisto.rotationAngle = 0.0f;
    callisto.isDwarfPlanet = false;
    callisto.isAsteroid = false;
    jupiter.moons.push_back(callisto);
    
    bodies.push_back(jupiter);
    
    // Saturn
    CelestialBody saturn;
    saturn.name = "Saturn";
    saturn.distanceFromSun = 9.5f;
    saturn.orbitalPeriod = 29.46f;
    saturn.rotationPeriod = 0.45f;
    saturn.radius = 3.0f;
    saturn.color = glm::vec3(0.9f, 0.8f, 0.6f);
    saturn.inclination = 2.5f;
    saturn.eccentricity = 0.057f;
    saturn.currentAngle = 0.0f;
    saturn.rotationAngle = 0.0f;
    saturn.isDwarfPlanet = false;
    saturn.isAsteroid = false;
    
    // Titan
    CelestialBody titan;
    titan.name = "Titan";
    titan.distanceFromSun = 0.0082f;
    titan.orbitalPeriod = 0.0438f;
    titan.rotationPeriod = 15.95f;
    titan.radius = 0.4f;
    titan.color = glm::vec3(0.8f, 0.7f, 0.5f);
    titan.inclination = 0.3f;
    titan.eccentricity = 0.029f;
    titan.currentAngle = 0.0f;
    titan.rotationAngle = 0.0f;
    titan.isDwarfPlanet = false;
    titan.isAsteroid = false;
    saturn.moons.push_back(titan);
    
    bodies.push_back(saturn);
    
    // Uranus
    CelestialBody uranus;
    uranus.name = "Uranus";
    uranus.distanceFromSun = 19.2f;
    uranus.orbitalPeriod = 84.01f;
    uranus.rotationPeriod = -0.72f; // Retrograde
    uranus.radius = 2.0f;
    uranus.color = glm::vec3(0.6f, 0.8f, 0.9f);
    uranus.inclination = 0.8f;
    uranus.eccentricity = 0.046f;
    uranus.currentAngle = 0.0f;
    uranus.rotationAngle = 0.0f;
    uranus.isDwarfPlanet = false;
    uranus.isAsteroid = false;
    bodies.push_back(uranus);
    
    // Neptune
    CelestialBody neptune;
    neptune.name = "Neptune";
    neptune.distanceFromSun = 30.0f;
    neptune.orbitalPeriod = 164.8f;
    neptune.rotationPeriod = 0.67f;
    neptune.radius = 1.9f;
    neptune.color = glm::vec3(0.3f, 0.5f, 0.9f);
    neptune.inclination = 1.8f;
    neptune.eccentricity = 0.01f;
    neptune.currentAngle = 0.0f;
    neptune.rotationAngle = 0.0f;
    neptune.isDwarfPlanet = false;
    neptune.isAsteroid = false;
    bodies.push_back(neptune);
    
    // Dwarf Planets
    // Pluto
    CelestialBody pluto;
    pluto.name = "Pluto";
    pluto.distanceFromSun = 39.5f;
    pluto.orbitalPeriod = 248.0f;
    pluto.rotationPeriod = -6.39f; // Retrograde
    pluto.radius = 0.18f;
    pluto.color = glm::vec3(0.8f, 0.7f, 0.6f);
    pluto.inclination = 17.2f;
    pluto.eccentricity = 0.248f;
    pluto.currentAngle = 0.0f;
    pluto.rotationAngle = 0.0f;
    pluto.isDwarfPlanet = true;
    pluto.isAsteroid = false;
    bodies.push_back(pluto);
    
    // Eris
    CelestialBody eris;
    eris.name = "Eris";
    eris.distanceFromSun = 68.0f;
    eris.orbitalPeriod = 557.0f;
    eris.rotationPeriod = 1.08f;
    eris.radius = 0.17f;
    eris.color = glm::vec3(0.9f, 0.9f, 0.9f);
    eris.inclination = 44.0f;
    eris.eccentricity = 0.44f;
    eris.currentAngle = 0.0f;
    eris.rotationAngle = 0.0f;
    eris.isDwarfPlanet = true;
    eris.isAsteroid = false;
    bodies.push_back(eris);
    
    // Ceres
    CelestialBody ceres;
    ceres.name = "Ceres";
    ceres.distanceFromSun = 2.77f;
    ceres.orbitalPeriod = 4.6f;
    ceres.rotationPeriod = 0.38f;
    ceres.radius = 0.08f;
    ceres.color = glm::vec3(0.7f, 0.6f, 0.5f);
    ceres.inclination = 10.6f;
    ceres.eccentricity = 0.08f;
    ceres.currentAngle = 0.0f;
    ceres.rotationAngle = 0.0f;
    ceres.isDwarfPlanet = true;
    ceres.isAsteroid = false;
    bodies.push_back(ceres);
    
    // Large Asteroids
    // Vesta
    CelestialBody vesta;
    vesta.name = "Vesta";
    vesta.distanceFromSun = 2.36f;
    vesta.orbitalPeriod = 3.63f;
    vesta.rotationPeriod = 0.22f;
    vesta.radius = 0.05f;
    vesta.color = glm::vec3(0.8f, 0.7f, 0.6f);
    vesta.inclination = 7.1f;
    vesta.eccentricity = 0.09f;
    vesta.currentAngle = 0.0f;
    vesta.rotationAngle = 0.0f;
    vesta.isDwarfPlanet = false;
    vesta.isAsteroid = true;
    bodies.push_back(vesta);
    
    // Pallas
    CelestialBody pallas;
    pallas.name = "Pallas";
    pallas.distanceFromSun = 2.77f;
    pallas.orbitalPeriod = 4.62f;
    pallas.rotationPeriod = 0.33f;
    pallas.radius = 0.05f;
    pallas.color = glm::vec3(0.7f, 0.6f, 0.5f);
    pallas.inclination = 34.8f;
    pallas.eccentricity = 0.23f;
    pallas.currentAngle = 0.0f;
    pallas.rotationAngle = 0.0f;
    pallas.isDwarfPlanet = false;
    pallas.isAsteroid = true;
    bodies.push_back(pallas);
    
    // Hygiea
    CelestialBody hygiea;
    hygiea.name = "Hygiea";
    hygiea.distanceFromSun = 3.14f;
    hygiea.orbitalPeriod = 5.56f;
    hygiea.rotationPeriod = 0.57f;
    hygiea.radius = 0.04f;
    hygiea.color = glm::vec3(0.6f, 0.5f, 0.4f);
    hygiea.inclination = 3.8f;
    hygiea.eccentricity = 0.12f;
    hygiea.currentAngle = 0.0f;
    hygiea.rotationAngle = 0.0f;
    hygiea.isDwarfPlanet = false;
    hygiea.isAsteroid = true;
    bodies.push_back(hygiea);
    
    generateAsteroidBelts();
    generateMagneticField();
    syncWithRealTime();
}

void SolarSystem::generateAsteroidBelts() {
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_real_distribution<> dist(0.0f, 1.0f);
    
    // Main asteroid belt (between Mars and Jupiter)
    for (int i = 0; i < 2000; ++i) {
        float angle = dist(gen) * 2.0f * glm::pi<float>();
        float distance = 2.2f + dist(gen) * 1.0f; // 2.2 to 3.2 AU
        float inclination = (dist(gen) - 0.5f) * 0.3f; // +/- 0.15 radians
        float yOffset = sin(inclination) * distance;
        
        glm::vec3 pos;
        pos.x = cos(angle) * distance;
        pos.y = yOffset;
        pos.z = sin(angle) * distance;
        asteroidBelt.push_back(pos);
    }
    
    // Kuiper belt (beyond Neptune)
    for (int i = 0; i < 3000; ++i) {
        float angle = dist(gen) * 2.0f * glm::pi<float>();
        float distance = 30.0f + dist(gen) * 20.0f; // 30 to 50 AU
        float inclination = (dist(gen) - 0.5f) * 0.5f; // +/- 0.25 radians
        float yOffset = sin(inclination) * distance;
        
        glm::vec3 pos;
        pos.x = cos(angle) * distance;
        pos.y = yOffset;
        pos.z = sin(angle) * distance;
        kuiperBelt.push_back(pos);
    }
}

void SolarSystem::generateMagneticField() {
    // Generate magnetic field lines for Earth
    int numLines = 16;
    int pointsPerLine = 50;
    
    for (int i = 0; i < numLines; ++i) {
        float angle = (float)i / numLines * 2.0f * glm::pi<float>();
        
        for (int j = 0; j < pointsPerLine; ++j) {
            float t = (float)j / pointsPerLine;
            float r = 1.5f + t * 4.0f; // Radius from 1.5 to 5.5
            
            // Dipole field line equation (simplified)
            float theta = t * glm::pi<float>();
            float x = r * sin(theta) * cos(angle);
            float y = r * cos(theta);
            float z = r * sin(theta) * sin(angle);
            
            magneticFieldLines.push_back(glm::vec3(x, y, z));
        }
    }
}

void SolarSystem::syncWithRealTime() {
    auto now = std::chrono::system_clock::now();
    auto today = std::chrono::system_clock::to_time_t(now);
    struct tm* tm_info = localtime(&today);
    
    float dayOfYear = (float)tm_info->tm_yday + 1; // 1-366
    float timeInYear = dayOfYear / 365.25f;
    
    // Set initial positions based on real time
    for (auto& body : bodies) {
        if (body.orbitalPeriod > 0) {
            body.currentAngle = (timeInYear / body.orbitalPeriod) * 2.0f * glm::pi<float>();
        }
        
        // Set rotation based on time of day
        float timeOfDay = (tm_info->tm_hour * 3600 + tm_info->tm_min * 60 + tm_info->tm_sec) / 86400.0f;
        if (body.rotationPeriod != 0) {
            body.rotationAngle = (timeOfDay / abs(body.rotationPeriod)) * 2.0f * glm::pi<float>();
        }
    }
    
    lastSyncTime = now;
}

void SolarSystem::update(float deltaTime) {
    if (paused) return;
    
    float scaledTime = deltaTime * timeScale;
    
    for (auto& body : bodies) {
        // Update orbital position
        if (body.orbitalPeriod > 0) {
            // Convert orbital period from years to radians per second
            float angularVelocity = (2.0f * glm::pi<float>()) / (body.orbitalPeriod * 365.25f * 24.0f * 3600.0f);
            body.currentAngle += angularVelocity * scaledTime;
        }
        
        // Update rotation
        if (body.rotationPeriod != 0) {
            float rotVelocity = (2.0f * glm::pi<float>()) / (abs(body.rotationPeriod) * 24.0f * 3600.0f);
            if (body.rotationPeriod < 0) rotVelocity = -rotVelocity; // Retrograde
            body.rotationAngle += rotVelocity * scaledTime;
        }
        
        // Update moons
        for (auto& moon : body.moons) {
            if (moon.orbitalPeriod > 0) {
                float angularVelocity = (2.0f * glm::pi<float>()) / (moon.orbitalPeriod * 365.25f * 24.0f * 3600.0f);
                moon.currentAngle += angularVelocity * scaledTime;
            }
            
            if (moon.rotationPeriod != 0) {
                float rotVelocity = (2.0f * glm::pi<float>()) / (abs(moon.rotationPeriod) * 24.0f * 3600.0f);
                moon.rotationAngle += rotVelocity * scaledTime;
            }
        }
    }
}

glm::vec3 SolarSystem::calculatePosition(const CelestialBody& body, float time) const {
    if (body.distanceFromSun == 0) {
        return glm::vec3(0.0f);
    }
    
    // Calculate elliptical orbit position
    float a = body.distanceFromSun; // Semi-major axis
    float e = body.eccentricity;
    
    // Mean anomaly
    float M = body.currentAngle;
    
    // Solve Kepler's equation for eccentric anomaly (simplified)
    float E = M;
    for (int i = 0; i < 5; ++i) {
        E = M + e * sin(E);
    }
    
    // True anomaly
    float v = 2.0f * atan2(sqrt(1 + e) * sin(E / 2), sqrt(1 - e) * cos(E / 2));
    
    // Distance from focus
    float r = a * (1 - e * cos(E));
    
    // Position in orbital plane
    float x = r * cos(v);
    float z = r * sin(v);
    
    // Apply inclination
    float inc = Utils::degToRad(body.inclination);
    float y = z * sin(inc);
    z = z * cos(inc);
    
    return glm::vec3(x, y, z);
}
