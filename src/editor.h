#pragma once

#include <string>
#include <vector>
#include "json_model.h"
#include "scene.h"
#include "gizmo.h"
#include "undo.h"
#include "imgui.h"

class Viewport;

struct AssetItem
{
    std::string name;
    std::string path;
    bool isDirectory;
};

enum class AssetViewMode
{
    List,
    Tile,
    Icon
};

enum class PreviewMode
{
    Primitive,
    Model,
    Scene,
    Text
};

class Editor
{
public:
    void Init();
    void Cleanup();
    void RenderUI();

private:
    Viewport* m_Viewport = nullptr;
    int m_CurrentPrimitive = 0;
    int m_LastViewportWidth = 0;
    int m_LastViewportHeight = 0;

    std::string m_RootPath;
    std::string m_CurrentPath;
    std::vector<AssetItem> m_AssetItems;
    int m_SelectedItem = -1;
    AssetViewMode m_ViewMode = AssetViewMode::List;
    float m_IconSize = 64.0f;

    PreviewMode m_PreviewMode = PreviewMode::Scene;
    ModelData m_LoadedModel;
    std::string m_TextContent;
    std::string m_PreviewFileName;
    bool m_IsDragging = false;
    ImVec2 m_LastMousePos;

    Scene m_Scene;
    bool m_ShowSceneWindow = true;
    int m_DragSourceItem = -1;
    
    Gizmo m_Gizmo;
    UndoSystem m_UndoSystem;
    bool m_ShowGrid = true;
    bool m_GizmoDragging = false;
    SceneObject m_BeforeTransform;
    
    void RenderViewportWindow();
    void RenderInspectorWindow();
    void RenderAssetBrowserWindow();
    void RenderSceneWindow();
    void RenderAssetList();
    void RenderAssetTile();
    void RenderAssetIcon();
    void RefreshAssetList();
    void ImportFile();
    void ImportFolder();
    void PreviewFile(const std::string& path);
    void LoadTextFile(const std::string& path);
    void UpdateSceneModel();
    void HandleDragDrop();
    void HandleKeyboardShortcuts();
    void RenderGrid();
    void RenderToolbar();
};
