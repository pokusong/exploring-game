#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#include "rendering/Texture.h"
#include <iostream>

Texture::Texture()
    : m_textureID(0)
    , m_width(0)
    , m_height(0)
    , m_channels(0)
{
}

Texture::~Texture() {
    if (m_textureID != 0) {
        glDeleteTextures(1, &m_textureID);
    }
}

bool Texture::loadFromFile(const std::string& filepath) {
    // Flip image vertically (OpenGL expects bottom-left origin)
    stbi_set_flip_vertically_on_load(true);

    // Force load with 4 channels (RGBA) for consistency across all textures
    unsigned char* data = stbi_load(filepath.c_str(), &m_width, &m_height, &m_channels, 4);
    if (!data) {
        std::cerr << "Failed to load texture: " << filepath << std::endl;
        std::cerr << "STB Error: " << stbi_failure_reason() << std::endl;
        return false;
    }

    // We requested 4 channels, so use RGBA
    bool result = loadFromMemory(data, m_width, m_height, 4);
    stbi_image_free(data);
    return result;
}

bool Texture::loadFromMemory(const unsigned char* data, int width, int height, int channels) {
    m_width = width;
    m_height = height;
    m_channels = channels;

    GLenum format = GL_RGB;
    if (channels == 4) {
        format = GL_RGBA;
    } else if (channels == 1) {
        format = GL_RED;
    }

    glGenTextures(1, &m_textureID);
    glBindTexture(GL_TEXTURE_2D, m_textureID);

    // Set texture parameters
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

    glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);

    glBindTexture(GL_TEXTURE_2D, 0);

    return true;
}

void Texture::bind(unsigned int slot) const {
    glActiveTexture(GL_TEXTURE0 + slot);
    glBindTexture(GL_TEXTURE_2D, m_textureID);
}

void Texture::unbind() const {
    glBindTexture(GL_TEXTURE_2D, 0);
}

// TextureManager implementation
TextureManager& TextureManager::getInstance() {
    static TextureManager instance;
    return instance;
}

TextureManager::~TextureManager() {
    unloadAll();
}

Texture* TextureManager::loadTexture(const std::string& name, const std::string& filepath) {
    // Check if already loaded
    auto it = m_textures.find(name);
    if (it != m_textures.end()) {
        return it->second;
    }

    Texture* texture = new Texture();
    if (!texture->loadFromFile(filepath)) {
        delete texture;
        return nullptr;
    }

    m_textures[name] = texture;
    return texture;
}

Texture* TextureManager::getTexture(const std::string& name) {
    auto it = m_textures.find(name);
    if (it != m_textures.end()) {
        return it->second;
    }
    return nullptr;
}

void TextureManager::unloadTexture(const std::string& name) {
    auto it = m_textures.find(name);
    if (it != m_textures.end()) {
        delete it->second;
        m_textures.erase(it);
    }
}

void TextureManager::unloadAll() {
    for (auto& pair : m_textures) {
        delete pair.second;
    }
    m_textures.clear();
}
