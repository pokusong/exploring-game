#pragma once

#include <glad/glad.h>
#define GLFW_INCLUDE_NONE
#include <glm/glm.hpp>
#include <string>

class Texture;

class Renderer {
public:
    Renderer();
    ~Renderer();

    bool init(const std::string& vertexPath, const std::string& fragmentPath);
    void cleanup();

    void beginFrame();
    void endFrame();

    void setProjection(const glm::mat4& projection);
    void setView(const glm::mat4& view);

    // Draw a colored rectangle
    void drawRect(float x, float y, float width, float height, const glm::vec3& color);

    // Draw a textured sprite
    void drawSprite(float x, float y, float width, float height, Texture* texture);

    // Draw a textured sprite with color tint
    void drawSprite(float x, float y, float width, float height, Texture* texture, const glm::vec3& tint);

    // Draw a tiled/repeating background that scrolls with camera
    void drawTiledBackground(Texture* texture, float cameraX, float screenWidth, float screenHeight);

private:
    bool loadShaders(const std::string& vertexPath, const std::string& fragmentPath);
    bool compileShader(GLuint shader, const char* source);
    std::string readFile(const std::string& path);

    GLuint m_shaderProgram;
    GLuint m_vao;
    GLuint m_vbo;
    GLuint m_ebo;

    // Uniform locations
    GLint m_projectionLoc;
    GLint m_viewLoc;
    GLint m_modelLoc;
    GLint m_colorOverrideLoc;
    GLint m_useColorOverrideLoc;
    GLint m_useTextureLoc;
    GLint m_textureLoc;

    glm::mat4 m_projection;
    glm::mat4 m_view;
};
