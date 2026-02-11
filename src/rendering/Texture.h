#pragma once

#include <glad/glad.h>
#include <string>
#include <unordered_map>

class Texture {
public:
    Texture();
    ~Texture();

    bool loadFromFile(const std::string& filepath);
    bool loadFromMemory(const unsigned char* data, int width, int height, int channels);
    
    void bind(unsigned int slot = 0) const;
    void unbind() const;

    int getWidth() const { return m_width; }
    int getHeight() const { return m_height; }
    GLuint getID() const { return m_textureID; }
    bool isValid() const { return m_textureID != 0; }

private:
    GLuint m_textureID;
    int m_width;
    int m_height;
    int m_channels;
};

// Simple texture manager to avoid loading the same texture multiple times
class TextureManager {
public:
    static TextureManager& getInstance();

    Texture* loadTexture(const std::string& name, const std::string& filepath);
    Texture* getTexture(const std::string& name);
    void unloadTexture(const std::string& name);
    void unloadAll();

private:
    TextureManager() = default;
    ~TextureManager();
    
    std::unordered_map<std::string, Texture*> m_textures;
};
