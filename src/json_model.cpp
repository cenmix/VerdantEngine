#include "json_model.h"
#include <fstream>
#include <sstream>
#include <string>

static std::string ReadFile(const std::string& path)
{
    std::ifstream file(path);
    if (!file.is_open()) return "";
    std::stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

static std::string Trim(const std::string& str)
{
    size_t start = str.find_first_not_of(" \t\n\r");
    if (start == std::string::npos) return "";
    size_t end = str.find_last_not_of(" \t\n\r");
    return str.substr(start, end - start + 1);
}

static std::string ExtractString(const std::string& json, size_t& pos)
{
    while (pos < json.size() && json[pos] != '"') pos++;
    if (pos >= json.size()) return "";
    pos++;
    size_t start = pos;
    while (pos < json.size() && json[pos] != '"') pos++;
    std::string result = json.substr(start, pos - start);
    pos++;
    return result;
}

static float ExtractNumber(const std::string& json, size_t& pos)
{
    while (pos < json.size() && (json[pos] < '0' || json[pos] > '9') && json[pos] != '-' && json[pos] != '.') pos++;
    if (pos >= json.size()) return 0.0f;
    size_t start = pos;
    while (pos < json.size() && ((json[pos] >= '0' && json[pos] <= '9') || json[pos] == '.' || json[pos] == '-' || json[pos] == 'e' || json[pos] == 'E' || json[pos] == '+'))
        pos++;
    return (float)atof(json.substr(start, pos - start).c_str());
}

static void SkipWhitespace(const std::string& json, size_t& pos)
{
    while (pos < json.size() && (json[pos] == ' ' || json[pos] == '\t' || json[pos] == '\n' || json[pos] == '\r'))
        pos++;
}

static void ExtractArray3(const std::string& json, size_t& pos, float* arr)
{
    while (pos < json.size() && json[pos] != '[') pos++;
    if (pos >= json.size()) return;
    pos++;
    for (int i = 0; i < 3; i++)
    {
        SkipWhitespace(json, pos);
        arr[i] = ExtractNumber(json, pos);
        SkipWhitespace(json, pos);
        if (pos < json.size() && json[pos] == ',') pos++;
    }
}

static bool FindKey(const std::string& json, size_t& pos, const std::string& key)
{
    std::string searchKey = "\"" + key + "\"";
    size_t found = json.find(searchKey, pos);
    if (found == std::string::npos) return false;
    pos = found + searchKey.length();
    return true;
}

static void ParseMesh(const std::string& json, size_t& pos, MeshData& mesh)
{
    size_t meshStart = pos;
    int braceCount = 0;
    while (pos < json.size())
    {
        if (json[pos] == '{') braceCount++;
        else if (json[pos] == '}') { braceCount--; if (braceCount == 0) break; }
        pos++;
    }
    std::string meshJson = json.substr(meshStart, pos - meshStart + 1);
    pos++;

    size_t p = 0;
    if (FindKey(meshJson, p, "name")) mesh.name = ExtractString(meshJson, p);
    p = 0;
    if (FindKey(meshJson, p, "type")) mesh.type = ExtractString(meshJson, p);
    p = 0;
    if (FindKey(meshJson, p, "transform"))
    {
        size_t tPos = p;
        if (FindKey(meshJson, tPos, "position")) ExtractArray3(meshJson, tPos, mesh.transform.position);
        tPos = p;
        if (FindKey(meshJson, tPos, "rotation")) ExtractArray3(meshJson, tPos, mesh.transform.rotation);
        tPos = p;
        if (FindKey(meshJson, tPos, "scale")) ExtractArray3(meshJson, tPos, mesh.transform.scale);
    }
    p = 0;
    if (FindKey(meshJson, p, "material"))
    {
        if (FindKey(meshJson, p, "color")) ExtractArray3(meshJson, p, mesh.material.color);
    }
}

bool JsonModelLoader::Load(const std::string& filePath, ModelData& outModel)
{
    std::string json = ReadFile(filePath);
    if (json.empty()) return false;

    outModel.meshes.clear();

    size_t pos = 0;
    if (FindKey(json, pos, "name")) outModel.name = ExtractString(json, pos);
    pos = 0;
    if (FindKey(json, pos, "version")) outModel.version = ExtractString(json, pos);

    pos = 0;
    if (FindKey(json, pos, "meshes"))
    {
        while (pos < json.size() && json[pos] != '[') pos++;
        if (pos < json.size()) pos++;

        while (pos < json.size())
        {
            SkipWhitespace(json, pos);
            if (pos >= json.size() || json[pos] == ']') break;
            if (json[pos] == '{')
            {
                MeshData mesh;
                ParseMesh(json, pos, mesh);
                outModel.meshes.push_back(mesh);
            }
            else pos++;
        }
    }

    return true;
}

bool JsonModelLoader::IsModelFile(const std::string& filePath)
{
    if (filePath.length() < 5) return false;
    std::string ext = filePath.substr(filePath.length() - 5);
    for (char& c : ext) c = tolower(c);
    return ext == ".json";
}
