#pragma once

#include <glm/glm.hpp>

class Camera {
public:
    Camera();
    ~Camera() = default;

    void init(float screenWidth, float screenHeight);
    void update(float deltaTime);

    // Follow a target position (usually player)
    void setTarget(const glm::vec2& target);

    // Get matrices for rendering
    glm::mat4 getViewMatrix() const;
    glm::mat4 getProjectionMatrix() const;

    // Camera properties
    glm::vec2 getPosition() const { return m_position; }
    void setPosition(const glm::vec2& position) { m_position = position; }

    // Screen dimensions
    float getScreenWidth() const { return m_screenWidth; }
    float getScreenHeight() const { return m_screenHeight; }

    // Camera bounds (can't scroll left past world start)
    void setMinX(float minX) { m_minX = minX; }

    // Screen shake (call on land, hit, etc.)
    void addShake(float amount, float duration);

    // Convert world coordinates to screen coordinates and vice versa
    glm::vec2 worldToScreen(const glm::vec2& worldPos) const;
    glm::vec2 screenToWorld(const glm::vec2& screenPos) const;

private:
    glm::vec2 m_position;       // Camera position (center of view)
    glm::vec2 m_targetPosition; // Where camera wants to be

    float m_screenWidth;
    float m_screenHeight;

    float m_smoothSpeed;  // How fast camera catches up to target
    float m_minX;         // Minimum X position (can't scroll left past this)
    float m_deadzoneWidth;

    // Screen shake
    float m_shakeAmount;
    float m_shakeTimer;
};
