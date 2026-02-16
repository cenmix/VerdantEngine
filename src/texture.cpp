#include "texture.h"
#include <windows.h>
#include <fstream>
#include <cmath>
#include <iostream>

TextureManager& TextureManager::GetInstance()
{
    static TextureManager instance;
    return instance;
}

TextureManager::~TextureManager()
{
    UnloadAll();
}

GLuint TextureManager::LoadTexture(const std::string& filePath)
{
    auto it = m_Textures.find(filePath);
    if (it != m_Textures.end())
    {
        return it->second;
    }
    
    GLuint textureId = LoadFromFile(filePath);
    if (textureId != 0)
    {
        m_Textures[filePath] = textureId;
        std::cout << "Texture loaded: " << filePath << " ID: " << textureId << std::endl;
    }
    else
    {
        std::cout << "Failed to load texture: " << filePath << std::endl;
    }
    return textureId;
}

void TextureManager::UnloadTexture(const std::string& filePath)
{
    auto it = m_Textures.find(filePath);
    if (it != m_Textures.end())
    {
        glDeleteTextures(1, &it->second);
        m_Textures.erase(it);
    }
}

void TextureManager::UnloadAll()
{
    for (auto& pair : m_Textures)
    {
        glDeleteTextures(1, &pair.second);
    }
    m_Textures.clear();
}

GLuint TextureManager::GetTexture(const std::string& filePath)
{
    auto it = m_Textures.find(filePath);
    if (it != m_Textures.end())
    {
        return it->second;
    }
    return 0;
}

bool TextureManager::IsLoaded(const std::string& filePath) const
{
    return m_Textures.find(filePath) != m_Textures.end();
}

GLuint TextureManager::CreateCheckerTexture(int width, int height)
{
    std::vector<unsigned char> data(width * height * 3);
    
    for (int y = 0; y < height; y++)
    {
        for (int x = 0; x < width; x++)
        {
            int idx = (y * width + x) * 3;
            bool checker = ((x / 8) + (y / 8)) % 2 == 0;
            if (checker)
            {
                data[idx + 0] = 255;
                data[idx + 1] = 0;
                data[idx + 2] = 0;
            }
            else
            {
                data[idx + 0] = 255;
                data[idx + 1] = 255;
                data[idx + 2] = 255;
            }
        }
    }
    
    GLuint textureId;
    glGenTextures(1, &textureId);
    glBindTexture(GL_TEXTURE_2D, textureId);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, data.data());
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    
    std::cout << "Created checker texture: ID=" << textureId << std::endl;
    
    return textureId;
}

GLuint TextureManager::LoadFromFile(const std::string& filePath)
{
    std::ifstream file(filePath, std::ios::binary);
    if (!file.is_open())
    {
        std::cout << "Cannot open file: " << filePath << std::endl;
        return 0;
    }
    
    file.seekg(0, std::ios::end);
    size_t fileSize = file.tellg();
    file.seekg(0, std::ios::beg);
    
    std::cout << "File size: " << fileSize << std::endl;
    
    if (fileSize < 54)
    {
        std::cout << "File too small" << std::endl;
        return 0;
    }
    
    unsigned char header[54];
    file.read((char*)header, 54);
    
    if (header[0] != 'B' || header[1] != 'M')
    {
        std::cout << "Not a BMP file: " << header[0] << header[1] << std::endl;
        return 0;
    }
    
    int dataPos = *(int*)&(header[0x0A]);
    int imageSize = *(int*)&(header[0x22]);
    int width = *(int*)&(header[0x12]);
    int height = *(int*)&(header[0x16]);
    int bpp = *(short*)&(header[0x1C]);
    
    std::cout << "BMP: " << width << "x" << height << " " << bpp << "bpp" << std::endl;
    
    int rowSize;
    int format;
    if (bpp == 32)
    {
        rowSize = width * 4;
        format = GL_RGBA;
    }
    else if (bpp == 24)
    {
        rowSize = width * 3;
        rowSize = (rowSize + 3) & ~3;
        format = GL_RGB;
    }
    else
    {
        std::cout << "Unsupported BPP: " << bpp << std::endl;
        return 0;
    }
    
    if (imageSize == 0) imageSize = rowSize * abs(height);
    if (dataPos == 0) dataPos = 54;
    
    std::vector<unsigned char> data(imageSize);
    file.seekg(dataPos, std::ios::beg);
    file.read((char*)data.data(), imageSize);
    file.close();
    
    std::vector<unsigned char> imageData;
    int actualRowSize = (bpp == 32) ? width * 4 : width * 3;
    
    bool flipY = height > 0;
    int absHeight = abs(height);
    imageData.resize(actualRowSize * absHeight);
    
    for (int y = 0; y < absHeight; y++)
    {
        int srcY = flipY ? (absHeight - 1 - y) : y;
        int srcOffset = srcY * rowSize;
        int dstOffset = y * actualRowSize;
        
        if (bpp == 32)
        {
            for (int x = 0; x < width; x++)
            {
                imageData[dstOffset + x * 4 + 0] = data[srcOffset + x * 4 + 2];
                imageData[dstOffset + x * 4 + 1] = data[srcOffset + x * 4 + 1];
                imageData[dstOffset + x * 4 + 2] = data[srcOffset + x * 4 + 0];
                imageData[dstOffset + x * 4 + 3] = data[srcOffset + x * 4 + 3];
            }
        }
        else
        {
            for (int x = 0; x < width; x++)
            {
                imageData[dstOffset + x * 3 + 0] = data[srcOffset + x * 3 + 2];
                imageData[dstOffset + x * 3 + 1] = data[srcOffset + x * 3 + 1];
                imageData[dstOffset + x * 3 + 2] = data[srcOffset + x * 3 + 0];
            }
        }
    }
    
    GLuint textureId;
    glGenTextures(1, &textureId);
    GLenum err = glGetError();
    if (err != GL_NO_ERROR)
    {
        std::cout << "glGenTextures error: " << err << std::endl;
        return 0;
    }
    
    glBindTexture(GL_TEXTURE_2D, textureId);
    err = glGetError();
    if (err != GL_NO_ERROR)
    {
        std::cout << "glBindTexture error: " << err << std::endl;
        return 0;
    }
    
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, format, width, absHeight, 0, format, GL_UNSIGNED_BYTE, imageData.data());
    err = glGetError();
    if (err != GL_NO_ERROR)
    {
        std::cout << "glTexImage2D error: " << err << " format: " << format << " w: " << width << " h: " << absHeight << std::endl;
        return 0;
    }
    
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    
    std::cout << "Texture created successfully: ID=" << textureId << std::endl;
    
    return textureId;
}
