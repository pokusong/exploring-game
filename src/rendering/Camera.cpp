#include "rendering/Camera.h"
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cstdlib>
#include <ctime>

Camera::Camera()
    : m_position(0.0f)
    , m_targetPosition(0.0f)
    , m_screenWidth(800.0f)
    , m_screenHeight(600.0f)
    , m_smoothSpeed(4.0f)
    , m_minX(0.0f)
    , m_deadzoneWidth(100.0f)
    , m_shakeAmount(0.0f)
    , m_shakeTimer(0.0f)
{
}

void Camera::init(float screenWidth, float screenHeight) {
    m_screenWidth = screenWidth;
    m_screenHeight = screenHeight;
    m_position = glm::vec2(screenWidth / 2.0f, screenHeight / 2.0f);
    m_targetPosition = m_position;
}

void Camera::setTarget(const glm::vec2& target) {
    // Target position is offset so player is slightly left of center
    m_targetPosition.x = target.x + 100.0f;
    m_targetPosition.y = m_screenHeight / 2.0f;  // Keep vertical centered

    // Clamp target to not go below minimum X
    float minCameraX = m_minX + m_screenWidth / 2.0f;
    if (m_targetPosition.x < minCameraX) {
        m_targetPosition.x = minCameraX;
    }
}

void Camera::addShake(float amount, float duration) {
    if (duration <= 0.0f || amount <= 0.0f) return;
    m_shakeTimer = duration;
    if (amount > m_shakeAmount) {
        m_shakeAmount = amount;
    }
}

void Camera::update(float deltaTime) {
    // Decay screen shake
    if (m_shakeTimer > 0.0f) {
        m_shakeTimer -= deltaTime;
        if (m_shakeTimer <= 0.0f) {
            m_shakeTimer = 0.0f;
            m_shakeAmount = 0.0f;
        } else {
            m_shakeAmount = m_shakeAmount * (m_shakeTimer / (m_shakeTimer + deltaTime));
        }
    }

    // Smooth interpolation towards target
    float t = 1.0f - std::exp(-m_smoothSpeed * deltaTime);
    float posX = m_position.x + (m_targetPosition.x - m_position.x) * t;
    float posY = m_position.y + (m_targetPosition.y - m_position.y) * t;

    // Add random shake offset
    if (m_shakeAmount > 0.0f) {
        posX += (static_cast<float>(rand()) / RAND_MAX * 2.0f - 1.0f) * m_shakeAmount;
        posY += (static_cast<float>(rand()) / RAND_MAX * 2.0f - 1.0f) * m_shakeAmount;
    }

    m_position.x = posX;
    m_position.y = posY;

    // Ensure camera doesn't go below minimum
    float minCameraX = m_minX + m_screenWidth / 2.0f;
    if (m_position.x < minCameraX) {
        m_position.x = minCameraX;
    }
}

glm::mat4 Camera::getViewMatrix() const {
    // View matrix translates world so camera position is at center
    glm::mat4 view = glm::mat4(1.0f);
    view = glm::translate(view, glm::vec3(-m_position.x + m_screenWidth / 2.0f,
                                          -m_position.y + m_screenHeight / 2.0f,
                                          0.0f));
    return view;
}

glm::mat4 Camera::getProjectionMatrix() const {
    // Orthographic projection for 2D
    return glm::ortho(0.0f, m_screenWidth, 0.0f, m_screenHeight, -1.0f, 1.0f);
}

glm::vec2 Camera::worldToScreen(const glm::vec2& worldPos) const {
    return worldPos - m_position + glm::vec2(m_screenWidth / 2.0f, m_screenHeight / 2.0f);
}

glm::vec2 Camera::screenToWorld(const glm::vec2& screenPos) const {
    return screenPos + m_position - glm::vec2(m_screenWidth / 2.0f, m_screenHeight / 2.0f);
}
