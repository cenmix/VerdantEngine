#pragma once

#include <string>
#include <vector>
#include "json_model.h"

enum class SceneObjectType
{
    Cube,
    Sphere,
    Plane,
    Cylinder,
    Cone,
    Camera
};

struct SceneObject
{
    std::string name;
    std::string type;
    Transform transform;
    Material material;
    bool visible = true;
    int parentIndex = -1;
    std::vector<int> children;
    
    bool IsCamera() const { return type == "Camera"; }
    bool IsPrimitive() const { return !IsCamera(); }
    bool HasParent() const { return parentIndex >= 0; }
    bool HasChildren() const { return !children.empty(); }
};

struct SceneCamera
{
    float distance = 5.0f;
    float rotX = 30.0f;
    float rotY = 45.0f;
    float target[3] = { 0.0f, 0.0f, 0.0f };
};

struct SceneData
{
    std::string name;
    std::vector<SceneObject> objects;
    int activeCameraIndex = 0;
};

class Scene
{
public:
    void New();
    bool Load(const std::string& filePath);
    bool Save(const std::string& filePath);
    
    void AddObject(const std::string& type);
    void AddCamera();
    void RemoveObject(int index);
    void DuplicateObject(int index);
    
    void FocusObject(int index);
    
    SceneData& GetData() { return m_Data; }
    const SceneData& GetData() const { return m_Data; }
    
    int GetSelectedIndex() const { return m_SelectedIndex; }
    void SetSelectedIndex(int index);
    
    const std::vector<int>& GetSelectedIndices() const { return m_SelectedIndices; }
    void AddToSelection(int index);
    void RemoveFromSelection(int index);
    void ClearSelection();
    bool IsSelected(int index) const;
    int GetSelectionCount() const { return (int)m_SelectedIndices.size(); }
    void SelectAll();
    
    bool IsDirty() const { return m_IsDirty; }
    void SetDirty(bool dirty) { m_IsDirty = dirty; }
    
    const std::string& GetFilePath() const { return m_FilePath; }
    
    SceneCamera& GetActiveCamera() { return m_ActiveCamera; }
    const SceneCamera& GetActiveCamera() const { return m_ActiveCamera; }
    
    int GetObjectCount() const { return (int)m_Data.objects.size(); }
    int GetCameraCount() const;
    int GetFirstCameraIndex() const;
    
    void SetParent(int childIndex, int parentIndex);
    void Unparent(int childIndex);
    int GetParent(int childIndex) const;
    const std::vector<int>& GetChildren(int parentIndex) const;
    bool IsAncestorOf(int potentialAncestor, int potentialDescendant) const;

private:
    SceneData m_Data;
    SceneCamera m_ActiveCamera;
    std::string m_FilePath;
    int m_SelectedIndex = -1;
    std::vector<int> m_SelectedIndices;
    bool m_IsDirty = false;
};
