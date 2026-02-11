#include "rendering/Renderer.h"
#include "rendering/Texture.h"
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <fstream>
#include <sstream>
#include <iostream>
#include <cmath>

Renderer::Renderer()
    : m_shaderProgram(0)
    , m_vao(0)
    , m_vbo(0)
    , m_ebo(0)
    , m_projectionLoc(-1)
    , m_viewLoc(-1)
    , m_modelLoc(-1)
    , m_colorOverrideLoc(-1)
    , m_useColorOverrideLoc(-1)
    , m_useTextureLoc(-1)
    , m_textureLoc(-1)
    , m_projection(1.0f)
    , m_view(1.0f)
{
}

Renderer::~Renderer() {
    cleanup();
}

bool Renderer::init(const std::string& vertexPath, const std::string& fragmentPath) {
    if (!loadShaders(vertexPath, fragmentPath)) {
        return false;
    }

    // Get uniform locations
    m_projectionLoc = glGetUniformLocation(m_shaderProgram, "projection");
    m_viewLoc = glGetUniformLocation(m_shaderProgram, "view");
    m_modelLoc = glGetUniformLocation(m_shaderProgram, "model");
    m_colorOverrideLoc = glGetUniformLocation(m_shaderProgram, "colorOverride");
    m_useColorOverrideLoc = glGetUniformLocation(m_shaderProgram, "useColorOverride");
    m_useTextureLoc = glGetUniformLocation(m_shaderProgram, "useTexture");
    m_textureLoc = glGetUniformLocation(m_shaderProgram, "texture1");

    // Create a unit quad with texture coordinates
    float vertices[] = {
        // Position     // TexCoord
        0.0f, 0.0f,     0.0f, 0.0f,
        1.0f, 0.0f,     1.0f, 0.0f,
        1.0f, 1.0f,     1.0f, 1.0f,
        0.0f, 1.0f,     0.0f, 1.0f
    };

    unsigned int indices[] = {
        0, 1, 2,
        2, 3, 0
    };

    glGenVertexArrays(1, &m_vao);
    glGenBuffers(1, &m_vbo);
    glGenBuffers(1, &m_ebo);

    glBindVertexArray(m_vao);

    glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

    // Position attribute
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    // Texture coordinate attribute
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindVertexArray(0);

    return true;
}

void Renderer::cleanup() {
    if (m_vao) {
        glDeleteVertexArrays(1, &m_vao);
        m_vao = 0;
    }
    if (m_vbo) {
        glDeleteBuffers(1, &m_vbo);
        m_vbo = 0;
    }
    if (m_ebo) {
        glDeleteBuffers(1, &m_ebo);
        m_ebo = 0;
    }
    if (m_shaderProgram) {
        glDeleteProgram(m_shaderProgram);
        m_shaderProgram = 0;
    }
}

void Renderer::beginFrame() {
    glClearColor(0.4f, 0.6f, 0.9f, 1.0f);  // Sky blue background
    glClear(GL_COLOR_BUFFER_BIT);

    glUseProgram(m_shaderProgram);
    glUniformMatrix4fv(m_projectionLoc, 1, GL_FALSE, glm::value_ptr(m_projection));
    glUniformMatrix4fv(m_viewLoc, 1, GL_FALSE, glm::value_ptr(m_view));
}

void Renderer::endFrame() {
    // Nothing to do here - swap buffers is handled by GLFW
}

void Renderer::setProjection(const glm::mat4& projection) {
    m_projection = projection;
    // Update the shader uniform immediately
    glUseProgram(m_shaderProgram);
    glUniformMatrix4fv(m_projectionLoc, 1, GL_FALSE, glm::value_ptr(m_projection));
}

void Renderer::setView(const glm::mat4& view) {
    m_view = view;
    // Update the shader uniform immediately so UI can use identity view
    glUseProgram(m_shaderProgram);
    glUniformMatrix4fv(m_viewLoc, 1, GL_FALSE, glm::value_ptr(m_view));
}

void Renderer::drawRect(float x, float y, float width, float height, const glm::vec3& color) {
    glUseProgram(m_shaderProgram);

    // Create model matrix to position and scale the unit quad
    glm::mat4 model = glm::mat4(1.0f);
    model = glm::translate(model, glm::vec3(x, y, 0.0f));
    model = glm::scale(model, glm::vec3(width, height, 1.0f));

    glUniformMatrix4fv(m_modelLoc, 1, GL_FALSE, glm::value_ptr(model));
    glUniform3f(m_colorOverrideLoc, color.r, color.g, color.b);
    glUniform1i(m_useColorOverrideLoc, 1);
    glUniform1i(m_useTextureLoc, 0);

    glBindVertexArray(m_vao);
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
}

void Renderer::drawSprite(float x, float y, float width, float height, Texture* texture) {
    if (!texture || !texture->isValid()) {
        drawRect(x, y, width, height, glm::vec3(1.0f, 0.0f, 1.0f));  // Magenta for missing texture
        return;
    }

    glUseProgram(m_shaderProgram);

    glm::mat4 model = glm::mat4(1.0f);
    model = glm::translate(model, glm::vec3(x, y, 0.0f));
    model = glm::scale(model, glm::vec3(width, height, 1.0f));

    glUniformMatrix4fv(m_modelLoc, 1, GL_FALSE, glm::value_ptr(model));
    glUniform1i(m_useColorOverrideLoc, 0);
    glUniform1i(m_useTextureLoc, 1);
    glUniform1i(m_textureLoc, 0);

    texture->bind(0);

    glBindVertexArray(m_vao);
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);

    texture->unbind();
}

void Renderer::drawSprite(float x, float y, float width, float height, Texture* texture, const glm::vec3& tint) {
    // For now, just draw the sprite (tinting would require shader modification)
    drawSprite(x, y, width, height, texture);
}

void Renderer::drawTiledBackground(Texture* texture, float cameraX, float screenWidth, float screenHeight) {
    if (!texture || !texture->isValid()) {
        return;
    }

    float texWidth = (float)texture->getWidth();
    float texHeight = (float)texture->getHeight();
    
    // Scale the background to fill the screen height while maintaining aspect ratio
    float scale = screenHeight / texHeight;
    float scaledWidth = texWidth * scale;
    float scaledHeight = screenHeight;
    
    // Stable tile start: floor so positions don't jump at boundaries
    float cameraLeft = cameraX - screenWidth / 2.0f;
    float startX = std::floor(cameraLeft / scaledWidth) * scaledWidth;
    
    // Draw enough tiles to cover the screen plus buffer
    int numTiles = (int)(screenWidth / scaledWidth) + 3;
    
    for (int i = 0; i < numTiles; i++) {
        float tileX = startX + (i * scaledWidth);
        drawSprite(tileX, 0.0f, scaledWidth, scaledHeight, texture);
    }
}

bool Renderer::loadShaders(const std::string& vertexPath, const std::string& fragmentPath) {
    std::string vertexSource = readFile(vertexPath);
    std::string fragmentSource = readFile(fragmentPath);

    if (vertexSource.empty() || fragmentSource.empty()) {
        std::cerr << "Failed to read shader files" << std::endl;
        return false;
    }

    GLuint vertexShader = glCreateShader(GL_VERTEX_SHADER);
    GLuint fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);

    if (!compileShader(vertexShader, vertexSource.c_str())) {
        std::cerr << "Failed to compile vertex shader" << std::endl;
        glDeleteShader(vertexShader);
        return false;
    }

    if (!compileShader(fragmentShader, fragmentSource.c_str())) {
        std::cerr << "Failed to compile fragment shader" << std::endl;
        glDeleteShader(vertexShader);
        glDeleteShader(fragmentShader);
        return false;
    }

    m_shaderProgram = glCreateProgram();
    glAttachShader(m_shaderProgram, vertexShader);
    glAttachShader(m_shaderProgram, fragmentShader);
    glLinkProgram(m_shaderProgram);

    GLint success;
    glGetProgramiv(m_shaderProgram, GL_LINK_STATUS, &success);
    if (!success) {
        char infoLog[512];
        glGetProgramInfoLog(m_shaderProgram, 512, nullptr, infoLog);
        std::cerr << "Shader program linking failed: " << infoLog << std::endl;
        glDeleteShader(vertexShader);
        glDeleteShader(fragmentShader);
        return false;
    }

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    return true;
}

bool Renderer::compileShader(GLuint shader, const char* source) {
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);

    GLint success;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        char infoLog[512];
        glGetShaderInfoLog(shader, 512, nullptr, infoLog);
        std::cerr << "Shader compilation failed: " << infoLog << std::endl;
        return false;
    }
    return true;
}

std::string Renderer::readFile(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        std::cerr << "Failed to open file: " << path << std::endl;
        return "";
    }

    std::stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}
