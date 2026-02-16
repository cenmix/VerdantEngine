#pragma once

#include <string>
#include <unordered_map>
#include <windows.h>
#include <GL/gl.h>

class TextureManager
{
public:
    static TextureManager& GetInstance();
    
    GLuint LoadTexture(const std::string& filePath);
    GLuint CreateCheckerTexture(int width = 64, int height = 64);
    void UnloadTexture(const std::string& filePath);
    void UnloadAll();
    GLuint GetTexture(const std::string& filePath);
    bool IsLoaded(const std::string& filePath) const;
    
private:
    TextureManager() = default;
    ~TextureManager();
    TextureManager(const TextureManager&) = delete;
    TextureManager& operator=(const TextureManager&) = delete;
    
    std::unordered_map<std::string, GLuint> m_Textures;
    
    GLuint LoadFromFile(const std::string& filePath);
};
