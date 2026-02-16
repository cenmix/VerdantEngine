#include "scene.h"
#include <fstream>
#include <sstream>

void Scene::New()
{
    m_Data.name = "Untitled";
    m_Data.objects.clear();
    m_FilePath.clear();
    m_SelectedIndex = -1;
    m_IsDirty = false;
    
    AddObject("Cube");
    AddCamera();
    m_SelectedIndex = 0;
}

int Scene::GetCameraCount() const
{
    int count = 0;
    for (const auto& obj : m_Data.objects)
    {
        if (obj.IsCamera()) count++;
    }
    return count;
}

int Scene::GetFirstCameraIndex() const
{
    for (int i = 0; i < (int)m_Data.objects.size(); i++)
    {
        if (m_Data.objects[i].IsCamera()) return i;
    }
    return -1;
}

void Scene::AddCamera()
{
    SceneObject obj;
    obj.name = "Camera_" + std::to_string(GetCameraCount());
    obj.type = "Camera";
    obj.transform.position[2] = 5.0f;
    m_Data.objects.push_back(obj);
    m_IsDirty = true;
}

void Scene::FocusObject(int index)
{
    if (index >= 0 && index < (int)m_Data.objects.size())
    {
        const auto& obj = m_Data.objects[index];
        m_ActiveCamera.target[0] = obj.transform.position[0];
        m_ActiveCamera.target[1] = obj.transform.position[1];
        m_ActiveCamera.target[2] = obj.transform.position[2];
        m_ActiveCamera.distance = 5.0f;
    }
}

static size_t FindKey(const std::string& content, size_t start, const std::string& key)
{
    std::string searchKey = "\"" + key + "\"";
    return content.find(searchKey, start);
}

static void SkipWhitespace(const std::string& content, size_t& pos)
{
    while (pos < content.size() && (content[pos] == ' ' || content[pos] == '\t' || content[pos] == '\n' || content[pos] == '\r'))
        pos++;
}

static std::string ExtractString(const std::string& content, size_t& pos)
{
    while (pos < content.size() && content[pos] != '"') pos++;
    if (pos >= content.size()) return "";
    pos++;
    size_t start = pos;
    while (pos < content.size() && content[pos] != '"') pos++;
    std::string result = content.substr(start, pos - start);
    pos++;
    return result;
}

static float ExtractNumber(const std::string& content, size_t& pos)
{
    while (pos < content.size() && (content[pos] < '0' || content[pos] > '9') && content[pos] != '-' && content[pos] != '.') pos++;
    if (pos >= content.size()) return 0.0f;
    size_t start = pos;
    while (pos < content.size() && ((content[pos] >= '0' && content[pos] <= '9') || content[pos] == '.' || content[pos] == '-' || content[pos] == 'e' || content[pos] == 'E' || content[pos] == '+'))
        pos++;
    return (float)atof(content.substr(start, pos - start).c_str());
}

static void ExtractArray3(const std::string& content, size_t& pos, float* arr)
{
    while (pos < content.size() && content[pos] != '[') pos++;
    if (pos >= content.size()) return;
    pos++;
    for (int i = 0; i < 3; i++) {
        SkipWhitespace(content, pos);
        arr[i] = ExtractNumber(content, pos);
        SkipWhitespace(content, pos);
        if (pos < content.size() && content[pos] == ',') pos++;
    }
}

bool Scene::Load(const std::string& filePath)
{
    std::ifstream file(filePath);
    if (!file.is_open()) return false;

    std::stringstream buffer;
    buffer << file.rdbuf();
    std::string content = buffer.str();
    file.close();

    m_Data.name.clear();
    m_Data.objects.clear();

    size_t pos = 0;
    pos = FindKey(content, 0, "name");
    if (pos != std::string::npos)
    {
        pos += 6;
        m_Data.name = ExtractString(content, pos);
    }

    pos = FindKey(content, 0, "activeCamera");
    if (pos != std::string::npos)
    {
        pos += 14;
        m_Data.activeCameraIndex = (int)ExtractNumber(content, pos);
    }

    pos = FindKey(content, 0, "camera");
    if (pos != std::string::npos)
    {
        size_t cPos = pos + 9;
        cPos = FindKey(content, cPos, "distance");
        if (cPos != std::string::npos) { cPos += 10; m_ActiveCamera.distance = ExtractNumber(content, cPos); }
        cPos = FindKey(content, pos, "rotX");
        if (cPos != std::string::npos) { cPos += 6; m_ActiveCamera.rotX = ExtractNumber(content, cPos); }
        cPos = FindKey(content, pos, "rotY");
        if (cPos != std::string::npos) { cPos += 6; m_ActiveCamera.rotY = ExtractNumber(content, cPos); }
        cPos = FindKey(content, pos, "target");
        if (cPos != std::string::npos) { cPos += 8; ExtractArray3(content, cPos, m_ActiveCamera.target); }
    }

    pos = FindKey(content, 0, "objects");
    if (pos != std::string::npos)
    {
        pos += 9;
        while (pos < content.size() && content[pos] != '[') pos++;
        if (pos < content.size()) pos++;

        while (pos < content.size())
        {
            SkipWhitespace(content, pos);
            if (pos >= content.size() || content[pos] == ']') break;

            if (content[pos] == '{')
            {
                size_t objStart = pos;
                int braceCount = 0;
                while (pos < content.size()) {
                    if (content[pos] == '{') braceCount++;
                    else if (content[pos] == '}') { braceCount--; if (braceCount == 0) break; }
                    pos++;
                }
                std::string objJson = content.substr(objStart, pos - objStart + 1);
                pos++;

                SceneObject obj;
                size_t p = 0;
                
                p = FindKey(objJson, 0, "name");
                if (p != std::string::npos) { p += 6; obj.name = ExtractString(objJson, p); }
                
                p = FindKey(objJson, 0, "type");
                if (p != std::string::npos) { p += 6; obj.type = ExtractString(objJson, p); }
                
                p = FindKey(objJson, 0, "visible");
                if (p != std::string::npos) {
                    p += 9;
                    SkipWhitespace(objJson, p);
                    if (p < objJson.size() && (objJson[p] == 't' || objJson[p] == '1')) obj.visible = true;
                    else obj.visible = false;
                }
                
                p = FindKey(objJson, 0, "parentIndex");
                if (p != std::string::npos) {
                    p += 13;
                    obj.parentIndex = (int)ExtractNumber(objJson, p);
                }
                
                p = FindKey(objJson, 0, "transform");
                if (p != std::string::npos) {
                    size_t tPos = p + 11;
                    tPos = FindKey(objJson, tPos, "position");
                    if (tPos != std::string::npos) { tPos += 10; ExtractArray3(objJson, tPos, obj.transform.position); }
                    tPos = FindKey(objJson, p, "rotation");
                    if (tPos != std::string::npos) { tPos += 10; ExtractArray3(objJson, tPos, obj.transform.rotation); }
                    tPos = FindKey(objJson, p, "scale");
                    if (tPos != std::string::npos) { tPos += 7; ExtractArray3(objJson, tPos, obj.transform.scale); }
                }
                
                p = FindKey(objJson, 0, "material");
                if (p != std::string::npos) {
                    size_t mPos = p + 10;
                    mPos = FindKey(objJson, mPos, "color");
                    if (mPos != std::string::npos) { mPos += 7; ExtractArray3(objJson, mPos, obj.material.color); }
                }

                m_Data.objects.push_back(obj);
            }
            else pos++;
        }
    }

    for (size_t i = 0; i < m_Data.objects.size(); i++)
    {
        int parentIdx = m_Data.objects[i].parentIndex;
        if (parentIdx >= 0 && parentIdx < (int)m_Data.objects.size())
        {
            m_Data.objects[parentIdx].children.push_back((int)i);
        }
    }

    m_FilePath = filePath;
    m_SelectedIndex = 0;
    m_IsDirty = false;
    return true;
}

bool Scene::Save(const std::string& filePath)
{
    std::ofstream file(filePath);
    if (!file.is_open()) return false;

    file << "{\n";
    file << "    \"name\": \"" << m_Data.name << "\",\n";
    file << "    \"activeCamera\": " << m_Data.activeCameraIndex << ",\n";
    file << "    \"camera\": {\n";
    file << "        \"distance\": " << m_ActiveCamera.distance << ",\n";
    file << "        \"rotX\": " << m_ActiveCamera.rotX << ",\n";
    file << "        \"rotY\": " << m_ActiveCamera.rotY << ",\n";
    file << "        \"target\": [" << m_ActiveCamera.target[0] << ", " << m_ActiveCamera.target[1] << ", " << m_ActiveCamera.target[2] << "]\n";
    file << "    },\n";
    file << "    \"objects\": [\n";

    for (size_t i = 0; i < m_Data.objects.size(); i++)
    {
        const auto& obj = m_Data.objects[i];
        file << "        {\n";
        file << "            \"name\": \"" << obj.name << "\",\n";
        file << "            \"type\": \"" << obj.type << "\",\n";
        file << "            \"visible\": " << (obj.visible ? "true" : "false") << ",\n";
        file << "            \"parentIndex\": " << obj.parentIndex << ",\n";
        file << "            \"transform\": {\n";
        file << "                \"position\": [" << obj.transform.position[0] << ", " << obj.transform.position[1] << ", " << obj.transform.position[2] << "],\n";
        file << "                \"rotation\": [" << obj.transform.rotation[0] << ", " << obj.transform.rotation[1] << ", " << obj.transform.rotation[2] << "],\n";
        file << "                \"scale\": [" << obj.transform.scale[0] << ", " << obj.transform.scale[1] << ", " << obj.transform.scale[2] << "]\n";
        file << "            },\n";
        file << "            \"material\": {\n";
        file << "                \"color\": [" << obj.material.color[0] << ", " << obj.material.color[1] << ", " << obj.material.color[2] << "]\n";
        file << "            }\n";
        file << "        }";
        if (i < m_Data.objects.size() - 1) file << ",";
        file << "\n";
    }

    file << "    ]\n";
    file << "}\n";

    file.close();
    m_FilePath = filePath;
    m_IsDirty = false;
    return true;
}

void Scene::AddObject(const std::string& type)
{
    SceneObject obj;
    obj.name = type + "_" + std::to_string(m_Data.objects.size());
    obj.type = type;
    m_Data.objects.push_back(obj);
    m_SelectedIndex = (int)m_Data.objects.size() - 1;
    m_IsDirty = true;
}

void Scene::RemoveObject(int index)
{
    if (index >= 0 && index < (int)m_Data.objects.size())
    {
        m_Data.objects.erase(m_Data.objects.begin() + index);
        if (m_SelectedIndex >= (int)m_Data.objects.size())
            m_SelectedIndex = (int)m_Data.objects.size() - 1;
        m_IsDirty = true;
    }
}

void Scene::DuplicateObject(int index)
{
    if (index >= 0 && index < (int)m_Data.objects.size())
    {
        SceneObject obj = m_Data.objects[index];
        obj.name = obj.name + "_copy";
        m_Data.objects.insert(m_Data.objects.begin() + index + 1, obj);
        m_SelectedIndex = index + 1;
        m_IsDirty = true;
    }
}

void Scene::SetSelectedIndex(int index)
{
    m_SelectedIndex = index;
    m_SelectedIndices.clear();
    if (index >= 0)
    {
        m_SelectedIndices.push_back(index);
    }
}

void Scene::AddToSelection(int index)
{
    if (index < 0 || index >= (int)m_Data.objects.size()) return;
    
    for (int idx : m_SelectedIndices)
    {
        if (idx == index) return;
    }
    
    m_SelectedIndices.push_back(index);
    
    if (m_SelectedIndices.size() == 1)
    {
        m_SelectedIndex = index;
    }
    else
    {
        m_SelectedIndex = m_SelectedIndices[0];
    }
}

void Scene::RemoveFromSelection(int index)
{
    for (auto it = m_SelectedIndices.begin(); it != m_SelectedIndices.end(); ++it)
    {
        if (*it == index)
        {
            m_SelectedIndices.erase(it);
            break;
        }
    }
    
    if (m_SelectedIndices.empty())
    {
        m_SelectedIndex = -1;
    }
    else
    {
        m_SelectedIndex = m_SelectedIndices[0];
    }
}

void Scene::ClearSelection()
{
    m_SelectedIndices.clear();
    m_SelectedIndex = -1;
}

bool Scene::IsSelected(int index) const
{
    for (int idx : m_SelectedIndices)
    {
        if (idx == index) return true;
    }
    return false;
}

void Scene::SelectAll()
{
    m_SelectedIndices.clear();
    for (int i = 0; i < (int)m_Data.objects.size(); i++)
    {
        m_SelectedIndices.push_back(i);
    }
    if (!m_SelectedIndices.empty())
    {
        m_SelectedIndex = m_SelectedIndices[0];
    }
}

void Scene::SetParent(int childIndex, int parentIndex)
{
    if (childIndex < 0 || childIndex >= (int)m_Data.objects.size()) return;
    if (parentIndex < 0 || parentIndex >= (int)m_Data.objects.size()) return;
    if (childIndex == parentIndex) return;
    if (IsAncestorOf(childIndex, parentIndex)) return;
    
    SceneObject& child = m_Data.objects[childIndex];
    
    if (child.parentIndex >= 0)
    {
        SceneObject& oldParent = m_Data.objects[child.parentIndex];
        for (auto it = oldParent.children.begin(); it != oldParent.children.end(); ++it)
        {
            if (*it == childIndex)
            {
                oldParent.children.erase(it);
                break;
            }
        }
    }
    
    child.parentIndex = parentIndex;
    m_Data.objects[parentIndex].children.push_back(childIndex);
    m_IsDirty = true;
}

void Scene::Unparent(int childIndex)
{
    if (childIndex < 0 || childIndex >= (int)m_Data.objects.size()) return;
    
    SceneObject& child = m_Data.objects[childIndex];
    if (child.parentIndex < 0) return;
    
    SceneObject& oldParent = m_Data.objects[child.parentIndex];
    for (auto it = oldParent.children.begin(); it != oldParent.children.end(); ++it)
    {
        if (*it == childIndex)
        {
            oldParent.children.erase(it);
            break;
        }
    }
    
    child.parentIndex = -1;
    m_IsDirty = true;
}

int Scene::GetParent(int childIndex) const
{
    if (childIndex < 0 || childIndex >= (int)m_Data.objects.size()) return -1;
    return m_Data.objects[childIndex].parentIndex;
}

const std::vector<int>& Scene::GetChildren(int parentIndex) const
{
    static const std::vector<int> empty;
    if (parentIndex < 0 || parentIndex >= (int)m_Data.objects.size()) return empty;
    return m_Data.objects[parentIndex].children;
}

bool Scene::IsAncestorOf(int potentialAncestor, int potentialDescendant) const
{
    if (potentialDescendant < 0 || potentialDescendant >= (int)m_Data.objects.size()) return false;
    
    int current = m_Data.objects[potentialDescendant].parentIndex;
    while (current >= 0)
    {
        if (current == potentialAncestor) return true;
        current = m_Data.objects[current].parentIndex;
    }
    return false;
}
