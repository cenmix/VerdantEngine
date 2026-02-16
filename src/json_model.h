#pragma once

#include <string>
#include <vector>

struct Transform
{
    float position[3] = {0.0f, 0.0f, 0.0f};
    float rotation[3] = {0.0f, 0.0f, 0.0f};
    float scale[3] = {1.0f, 1.0f, 1.0f};
};

struct Material
{
    float color[3] = {1.0f, 1.0f, 1.0f};
    std::string diffuseTexture;
    float uvScale[2] = {1.0f, 1.0f};
    float uvOffset[2] = {0.0f, 0.0f};
};

struct MeshData
{
    std::string name;
    std::string type;
    Transform transform;
    Material material;
};

struct ModelData
{
    std::string name;
    std::string version;
    std::vector<MeshData> meshes;
};

class JsonModelLoader
{
public:
    static bool Load(const std::string& filePath, ModelData& outModel);
    static bool IsModelFile(const std::string& filePath);
};
