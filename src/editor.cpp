#include "editor.h"
#include "viewport.h"
#include "json_model.h"
#include <windows.h>
#include <GL/gl.h>
#include "imgui.h"
#include "imgui_internal.h"
#include "primitives.h"
#include <filesystem>
#include <fstream>
#include <sstream>
#include <commdlg.h>
#include <shlobj.h>
#include <functional>

namespace fs = std::filesystem;

#define ICON_FOLDER     "[D]"
#define ICON_FILE       "[F]"
#define ICON_FOLDER_LARGE "D"
#define ICON_FILE_LARGE  "F"

static const char* primitive_names[] = { "Cube", "Sphere", "Plane", "Cylinder", "Cone" };
static const char* object_types[] = { "Cube", "Sphere", "Plane", "Cylinder", "Cone" };

static std::string OpenFileBrowser(const char* filter = "All Files\0*.*\0")
{
    char filename[MAX_PATH] = {0};

    OPENFILENAMEA ofn;
    ZeroMemory(&ofn, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = NULL;
    ofn.lpstrFilter = filter;
    ofn.lpstrFile = filename;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_EXPLORER | OFN_FILEMUSTEXIST;

    if (GetOpenFileNameA(&ofn))
    {
        return std::string(filename);
    }
    return "";
}

static std::string SaveFileBrowser(const char* filter = "All Files\0*.*\0", const char* defaultExt = "")
{
    char filename[MAX_PATH] = {0};

    OPENFILENAMEA ofn;
    ZeroMemory(&ofn, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = NULL;
    ofn.lpstrFilter = filter;
    ofn.lpstrFile = filename;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_EXPLORER | OFN_OVERWRITEPROMPT;
    ofn.lpstrDefExt = defaultExt;

    if (GetSaveFileNameA(&ofn))
    {
        return std::string(filename);
    }
    return "";
}

static std::string OpenFolderBrowser()
{
    BROWSEINFOA bi;
    ZeroMemory(&bi, sizeof(bi));
    bi.lpszTitle = "Select Folder";
    bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;

    LPITEMIDLIST pidl = SHBrowseForFolderA(&bi);
    if (pidl)
    {
        char path[MAX_PATH] = {0};
        SHGetPathFromIDListA(pidl, path);
        CoTaskMemFree(pidl);
        return std::string(path);
    }
    return "";
}

void Editor::Init()
{
    m_Viewport = new Viewport();
    m_Viewport->Init();

    m_RootPath = fs::current_path().string();
    m_CurrentPath = m_RootPath;
    RefreshAssetList();

    m_Scene.New();
    m_PreviewMode = PreviewMode::Scene;
    m_Gizmo.SetMode(GizmoMode::Translate);
}

void Editor::Cleanup()
{
    if (m_Viewport)
    {
        m_Viewport->Cleanup();
        delete m_Viewport;
        m_Viewport = nullptr;
    }
}

void Editor::RenderUI()
{
    HandleKeyboardShortcuts();
    HandleDragDrop();
    RenderToolbar();
    RenderViewportWindow();
    RenderInspectorWindow();
    RenderAssetBrowserWindow();
    RenderSceneWindow();
}

void Editor::HandleKeyboardShortcuts()
{
    ImGuiIO& io = ImGui::GetIO();
    
    if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_Z))
    {
        m_UndoSystem.Undo();
        m_Scene.SetDirty(true);
    }
    if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_Y))
    {
        m_UndoSystem.Redo();
        m_Scene.SetDirty(true);
    }
    if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_S))
    {
        if (m_Scene.GetFilePath().empty())
        {
            std::string path = SaveFileBrowser("VerdantEngine Scene\0*.ve\0", "ve");
            if (!path.empty())
            {
                if (path.substr(path.length() - 3) != ".ve")
                    path += ".ve";
                m_Scene.Save(path);
            }
        }
        else
        {
            m_Scene.Save(m_Scene.GetFilePath());
        }
    }
    if (ImGui::IsKeyPressed(ImGuiKey_Delete))
    {
        int idx = m_Scene.GetSelectedIndex();
        if (idx >= 0 && idx < (int)m_Scene.GetData().objects.size())
        {
            SceneObject obj = m_Scene.GetData().objects[idx];
            auto action = std::make_unique<RemoveObjectAction>(&m_Scene.GetData(), obj, idx);
            m_UndoSystem.ExecuteAction(std::move(action));
            m_Scene.SetSelectedIndex(-1);
            m_Scene.SetDirty(true);
        }
    }
    if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_D))
    {
        int idx = m_Scene.GetSelectedIndex();
        if (idx >= 0 && idx < (int)m_Scene.GetData().objects.size())
        {
            m_Scene.DuplicateObject(idx);
        }
    }
    if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_A))
    {
        m_Scene.SelectAll();
    }
    if (ImGui::IsKeyPressed(ImGuiKey_E))
    {
        m_Gizmo.SetMode(GizmoMode::Rotate);
    }
    if (ImGui::IsKeyPressed(ImGuiKey_R))
    {
        m_Gizmo.SetMode(GizmoMode::Scale);
    }
    if (ImGui::IsKeyPressed(ImGuiKey_T))
    {
        m_Gizmo.SetMode(GizmoMode::Translate);
    }
    if (ImGui::IsKeyPressed(ImGuiKey_G))
    {
        m_ShowGrid = !m_ShowGrid;
    }
    if (ImGui::IsKeyPressed(ImGuiKey_F))
    {
        int idx = m_Scene.GetSelectedIndex();
        if (idx >= 0)
        {
            m_Scene.FocusObject(idx);
        }
    }
    if (ImGui::IsKeyPressed(ImGuiKey_H))
    {
        int idx = m_Scene.GetSelectedIndex();
        if (idx >= 0 && idx < (int)m_Scene.GetData().objects.size())
        {
            m_Scene.GetData().objects[idx].visible = !m_Scene.GetData().objects[idx].visible;
            m_Scene.SetDirty(true);
        }
    }
    
    if (!io.WantCaptureKeyboard)
    {
        SceneCamera& cam = m_Scene.GetActiveCamera();
        float moveSpeed = 0.1f;
        
        float rotYRad = cam.rotY * 3.14159f / 180.0f;
        float forward[3];
        forward[0] = -sinf(rotYRad);
        forward[1] = 0.0f;
        forward[2] = -cosf(rotYRad);
        
        if (ImGui::IsKeyDown(ImGuiKey_W))
        {
            cam.target[0] += forward[0] * moveSpeed;
            cam.target[2] += forward[2] * moveSpeed;
        }
        if (ImGui::IsKeyDown(ImGuiKey_S))
        {
            cam.target[0] -= forward[0] * moveSpeed;
            cam.target[2] -= forward[2] * moveSpeed;
        }
        if (ImGui::IsKeyDown(ImGuiKey_A))
        {
            cam.target[0] -= forward[2] * moveSpeed;
            cam.target[2] += forward[0] * moveSpeed;
        }
        if (ImGui::IsKeyDown(ImGuiKey_D))
        {
            cam.target[0] += forward[2] * moveSpeed;
            cam.target[2] -= forward[0] * moveSpeed;
        }
        if (ImGui::IsKeyDown(ImGuiKey_Q))
        {
            cam.target[1] -= moveSpeed;
        }
        if (ImGui::IsKeyDown(ImGuiKey_Space))
        {
            cam.target[1] += moveSpeed;
        }
    }
}

void Editor::RenderToolbar()
{
    ImGui::BeginMainMenuBar();
    
    if (ImGui::BeginMenu("File"))
    {
        if (ImGui::MenuItem("New", "Ctrl+N"))
        {
            m_Scene.New();
            m_UndoSystem.Clear();
            m_PreviewMode = PreviewMode::Scene;
        }
        if (ImGui::MenuItem("Open...", "Ctrl+O"))
        {
            std::string path = OpenFileBrowser("VerdantEngine Scene\0*.ve\0");
            if (!path.empty() && m_Scene.Load(path))
            {
                m_UndoSystem.Clear();
                m_PreviewMode = PreviewMode::Scene;
            }
        }
        if (ImGui::MenuItem("Save", "Ctrl+S"))
        {
            if (m_Scene.GetFilePath().empty())
            {
                std::string path = SaveFileBrowser("VerdantEngine Scene\0*.ve\0", "ve");
                if (!path.empty())
                {
                    if (path.substr(path.length() - 3) != ".ve")
                        path += ".ve";
                    m_Scene.Save(path);
                }
            }
            else
            {
                m_Scene.Save(m_Scene.GetFilePath());
            }
        }
        if (ImGui::MenuItem("Save As...", NULL))
        {
            std::string path = SaveFileBrowser("VerdantEngine Scene\0*.ve\0", "ve");
            if (!path.empty())
            {
                if (path.substr(path.length() - 3) != ".ve")
                    path += ".ve";
                m_Scene.Save(path);
            }
        }
        ImGui::EndMenu();
    }
    
    if (ImGui::BeginMenu("Edit"))
    {
        if (ImGui::MenuItem("Undo", "Ctrl+Z", false, m_UndoSystem.CanUndo()))
        {
            m_UndoSystem.Undo();
            m_Scene.SetDirty(true);
        }
        if (ImGui::MenuItem("Redo", "Ctrl+Y", false, m_UndoSystem.CanRedo()))
        {
            m_UndoSystem.Redo();
            m_Scene.SetDirty(true);
        }
        ImGui::Separator();
        if (ImGui::MenuItem("Delete", "Delete"))
        {
            int idx = m_Scene.GetSelectedIndex();
            if (idx >= 0 && idx < (int)m_Scene.GetData().objects.size())
            {
                SceneObject obj = m_Scene.GetData().objects[idx];
                auto action = std::make_unique<RemoveObjectAction>(&m_Scene.GetData(), obj, idx);
                m_UndoSystem.ExecuteAction(std::move(action));
                m_Scene.SetSelectedIndex(-1);
            }
        }
        if (ImGui::MenuItem("Duplicate", "Ctrl+D"))
        {
            int idx = m_Scene.GetSelectedIndex();
            if (idx >= 0) m_Scene.DuplicateObject(idx);
        }
        ImGui::EndMenu();
    }
    
    if (ImGui::BeginMenu("View"))
    {
        ImGui::MenuItem("Grid", "G", &m_ShowGrid);
        ImGui::EndMenu();
    }
    
    ImGui::EndMainMenuBar();
    
    ImGui::Begin("Tools");
    
    GizmoMode mode = m_Gizmo.GetMode();
    if (ImGui::RadioButton("Move (T)", mode == GizmoMode::Translate))
        m_Gizmo.SetMode(GizmoMode::Translate);
    if (ImGui::RadioButton("Rotate (E)", mode == GizmoMode::Rotate))
        m_Gizmo.SetMode(GizmoMode::Rotate);
    if (ImGui::RadioButton("Scale (R)", mode == GizmoMode::Scale))
        m_Gizmo.SetMode(GizmoMode::Scale);
    
    ImGui::Separator();
    ImGui::Checkbox("Grid (G)", &m_ShowGrid);
    
    ImGui::Separator();
    if (m_UndoSystem.CanUndo())
        ImGui::Text("Undo: %s", m_UndoSystem.GetUndoName().c_str());
    else
        ImGui::Text("Undo: -");
    if (m_UndoSystem.CanRedo())
        ImGui::Text("Redo: %s", m_UndoSystem.GetRedoName().c_str());
    else
        ImGui::Text("Redo: -");
    
    ImGui::End();
}

void Editor::RenderGrid()
{
    glDisable(GL_LIGHTING);
    glColor3f(0.3f, 0.3f, 0.3f);
    glLineWidth(1.0f);
    
    float gridSize = 20.0f;
    float gridStep = 1.0f;
    
    glBegin(GL_LINES);
    for (float i = -gridSize; i <= gridSize; i += gridStep)
    {
        if (i == 0.0f)
        {
            glColor3f(0.5f, 0.2f, 0.2f);
        }
        else
        {
            glColor3f(0.3f, 0.3f, 0.3f);
        }
        glVertex3f(i, 0.0f, -gridSize);
        glVertex3f(i, 0.0f, gridSize);
        
        if (i == 0.0f)
        {
            glColor3f(0.2f, 0.2f, 0.5f);
        }
        else
        {
            glColor3f(0.3f, 0.3f, 0.3f);
        }
        glVertex3f(-gridSize, 0.0f, i);
        glVertex3f(gridSize, 0.0f, i);
    }
    glEnd();
    
    glEnable(GL_LIGHTING);
}

void Editor::HandleDragDrop()
{
    if (ImGui::BeginDragDropSource(ImGuiDragDropFlags_SourceAllowNullID))
    {
        if (m_DragSourceItem >= 0 && m_DragSourceItem < (int)m_AssetItems.size())
        {
            const auto& item = m_AssetItems[m_DragSourceItem];
            if (!item.isDirectory)
            {
                ImGui::SetDragDropPayload("ASSET_FILE", item.path.c_str(), item.path.size() + 1);
                ImGui::Text("Drop: %s", item.name.c_str());
            }
        }
        ImGui::EndDragDropSource();
    }
}

void Editor::RenderViewportWindow()
{
    ImGui::SetNextWindowSize(ImVec2(800, 600), ImGuiCond_FirstUseEver);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
    ImGui::Begin("Viewport", nullptr, ImGuiWindowFlags_NoScrollbar);

    ImGui::PopStyleVar();

    ImVec2 avail_size = ImGui::GetContentRegionAvail();
    int width = (int)avail_size.x;
    int height = (int)avail_size.y;

    if (width > 0 && height > 0 && m_Viewport)
    {
        if (width != m_LastViewportWidth || height != m_LastViewportHeight)
        {
            m_Viewport->Resize(width, height);
            m_LastViewportWidth = width;
            m_LastViewportHeight = height;
        }

        SceneCamera& cam = m_Scene.GetActiveCamera();

        if (m_PreviewMode == PreviewMode::Primitive)
        {
            m_Viewport->Render(m_CurrentPrimitive, cam.distance, cam.rotX, cam.rotY);
            ImGui::Image((ImTextureID)(intptr_t)m_Viewport->GetTexture(), ImVec2((float)width, (float)height));
        }
        else if (m_PreviewMode == PreviewMode::Model)
        {
            m_Viewport->RenderModel(m_LoadedModel, cam.distance, cam.rotX, cam.rotY);
            ImGui::Image((ImTextureID)(intptr_t)m_Viewport->GetTexture(), ImVec2((float)width, (float)height));
        }
        else if (m_PreviewMode == PreviewMode::Scene)
        {
            UpdateSceneModel();
            
            int selectedIndex = m_Scene.GetSelectedIndex();
            SceneObject* selectedObj = nullptr;
            if (selectedIndex >= 0 && selectedIndex < (int)m_Scene.GetData().objects.size())
            {
                SceneObject& obj = m_Scene.GetData().objects[selectedIndex];
                if (!obj.IsCamera())
                {
                    selectedObj = &obj;
                }
            }
            
            float gizmoWorldScale = cam.distance * 0.25f;
            
            if (selectedObj != nullptr)
            {
                m_Gizmo.SetPosition(selectedObj->transform.position[0], selectedObj->transform.position[1], selectedObj->transform.position[2]);
                m_Gizmo.SetScale(gizmoWorldScale);
                m_Viewport->RenderModelWithGridAndGizmo(m_LoadedModel, m_Gizmo, cam.distance, cam.rotX, cam.rotY, 
                                                        cam.target[0], cam.target[1], cam.target[2], m_ShowGrid);
            }
            else
            {
                m_Viewport->RenderModelWithGrid(m_LoadedModel, cam.distance, cam.rotX, cam.rotY, 
                                                cam.target[0], cam.target[1], cam.target[2], m_ShowGrid);
            }
            
            ImGui::Image((ImTextureID)(intptr_t)m_Viewport->GetTexture(), ImVec2((float)width, (float)height));
            
            if (selectedObj != nullptr)
            {
                ImVec2 imageMin = ImGui::GetItemRectMin();
                ImVec2 imageMax = ImGui::GetItemRectMax();
                ImVec2 mousePos = ImGui::GetMousePos();
                
                GizmoCamera gizmoCam;
                gizmoCam.distance = cam.distance;
                gizmoCam.rotX = cam.rotX;
                gizmoCam.rotY = cam.rotY;
                gizmoCam.target[0] = cam.target[0];
                gizmoCam.target[1] = cam.target[1];
                gizmoCam.target[2] = cam.target[2];
                gizmoCam.fov = 45.0f;
                gizmoCam.viewportWidth = (int)(imageMax.x - imageMin.x);
                gizmoCam.viewportHeight = (int)(imageMax.y - imageMin.y);
                
                float localMouseX = mousePos.x - imageMin.x;
                float localMouseY = mousePos.y - imageMin.y;
                
                if (!m_Gizmo.IsDragging())
                {
                    GizmoAxis hovered = m_Gizmo.PickAxis(localMouseX, localMouseY, gizmoCam);
                    m_Gizmo.SetHoveredAxis(hovered);
                }
                
                if (m_Gizmo.IsDragging())
                {
                    if (ImGui::IsMouseDown(ImGuiMouseButton_Left))
                    {
                        ImVec2 delta;
                        delta.x = mousePos.x - m_LastMousePos.x;
                        delta.y = mousePos.y - m_LastMousePos.y;
                        
                        if (delta.x != 0.0f || delta.y != 0.0f)
                        {
                            m_Gizmo.UpdateDrag(delta.x, delta.y, gizmoCam);
                            float* deltaTransform = m_Gizmo.GetDeltaTransform();
                            
                            GizmoMode mode = m_Gizmo.GetMode();
                            if (mode == GizmoMode::Translate)
                            {
                                selectedObj->transform.position[0] += deltaTransform[0];
                                selectedObj->transform.position[1] += deltaTransform[1];
                                selectedObj->transform.position[2] += deltaTransform[2];
                            }
                            else if (mode == GizmoMode::Rotate)
                            {
                                selectedObj->transform.rotation[0] += deltaTransform[0];
                                selectedObj->transform.rotation[1] += deltaTransform[1];
                                selectedObj->transform.rotation[2] += deltaTransform[2];
                            }
                            else if (mode == GizmoMode::Scale)
                            {
                                selectedObj->transform.scale[0] += deltaTransform[0];
                                selectedObj->transform.scale[1] += deltaTransform[1];
                                selectedObj->transform.scale[2] += deltaTransform[2];
                            }
                            
                            m_Gizmo.GetDeltaTransform()[0] = 0;
                            m_Gizmo.GetDeltaTransform()[1] = 0;
                            m_Gizmo.GetDeltaTransform()[2] = 0;
                            
                            m_LastMousePos = mousePos;
                            m_Scene.SetDirty(true);
                        }
                    }
                    else
                    {
                        int selectedIndex = m_Scene.GetSelectedIndex();
                        if (selectedIndex >= 0 && selectedIndex < (int)m_Scene.GetData().objects.size())
                        {
                            SceneObject& afterTransform = m_Scene.GetData().objects[selectedIndex];
                            bool hasChanged = false;
                            for (int i = 0; i < 3; i++)
                            {
                                if (m_BeforeTransform.transform.position[i] != afterTransform.transform.position[i] ||
                                    m_BeforeTransform.transform.rotation[i] != afterTransform.transform.rotation[i] ||
                                    m_BeforeTransform.transform.scale[i] != afterTransform.transform.scale[i])
                                {
                                    hasChanged = true;
                                    break;
                                }
                            }
                            
                            if (hasChanged)
                            {
                                auto action = std::make_unique<TransformAction>(
                                    &m_Scene.GetData(), selectedIndex,
                                    m_BeforeTransform.transform.position, m_BeforeTransform.transform.rotation, m_BeforeTransform.transform.scale,
                                    afterTransform.transform.position, afterTransform.transform.rotation, afterTransform.transform.scale
                                );
                                m_UndoSystem.ExecuteAction(std::move(action));
                            }
                        }
                        
                        m_Gizmo.EndDrag();
                        m_GizmoDragging = false;
                    }
                }
                else
                {
                    GizmoAxis hovered = m_Gizmo.GetHoveredAxis();
                    if (hovered != GizmoAxis::None && ImGui::IsMouseClicked(ImGuiMouseButton_Left))
                    {
                        m_Gizmo.BeginDrag(hovered);
                        m_GizmoDragging = true;
                        m_BeforeTransform = *selectedObj;
                        m_LastMousePos = mousePos;
                    }
                }
            }
            
            if (ImGui::BeginDragDropTarget())
            {
                const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("ASSET_FILE");
                if (payload)
                {
                    const char* path = (const char*)payload->Data;
                    if (JsonModelLoader::IsModelFile(path))
                    {
                        ModelData modelData;
                        if (JsonModelLoader::Load(path, modelData))
                        {
                            for (const auto& mesh : modelData.meshes)
                            {
                                SceneObject obj;
                                obj.name = mesh.name;
                                obj.type = mesh.type;
                                obj.transform = mesh.transform;
                                obj.material = mesh.material;
                                int idx = (int)m_Scene.GetData().objects.size();
                                auto action = std::make_unique<AddObjectAction>(&m_Scene.GetData(), obj, idx);
                                m_UndoSystem.ExecuteAction(std::move(action));
                            }
                            m_Scene.SetDirty(true);
                        }
                    }
                }
                ImGui::EndDragDropTarget();
            }
        }
        else if (m_PreviewMode == PreviewMode::Text)
        {
            ImGui::BeginChild("TextPreview", ImVec2(0, 0), true);
            ImGui::Text("File: %s", m_PreviewFileName.c_str());
            ImGui::Separator();
            ImGui::TextWrapped("%s", m_TextContent.c_str());
            ImGui::EndChild();
        }

        if (m_PreviewMode == PreviewMode::Primitive || m_PreviewMode == PreviewMode::Model || m_PreviewMode == PreviewMode::Scene)
        {
            float wheel = ImGui::GetIO().MouseWheel;
            if (ImGui::IsItemHovered() && wheel != 0.0f)
            {
                cam.distance -= wheel * 0.5f;
                if (cam.distance < 1.0f) cam.distance = 1.0f;
                if (cam.distance > 50.0f) cam.distance = 50.0f;
            }

            bool isRotating = ImGui::IsMouseDown(ImGuiMouseButton_Right);
            
            if (m_IsDragging)
            {
                if (isRotating)
                {
                    ImVec2 mousePos = ImGui::GetMousePos();
                    ImVec2 delta;
                    delta.x = mousePos.x - m_LastMousePos.x;
                    delta.y = mousePos.y - m_LastMousePos.y;
                    
                    cam.rotY += delta.x * 0.5f;
                    cam.rotX += delta.y * 0.5f;
                    
                    while (cam.rotX < 0.0f) cam.rotX += 360.0f;
                    while (cam.rotX >= 360.0f) cam.rotX -= 360.0f;
                    
                    while (cam.rotY < 0.0f) cam.rotY += 360.0f;
                    while (cam.rotY >= 360.0f) cam.rotY -= 360.0f;
                    
                    m_LastMousePos = mousePos;
                }
                else
                {
                    m_IsDragging = false;
                }
            }
            else
            {
                if (ImGui::IsItemHovered() && isRotating)
                {
                    m_IsDragging = true;
                    m_LastMousePos = ImGui::GetMousePos();
                }
            }
        }
    }

    ImGui::End();
}

void Editor::RenderInspectorWindow()
{
    ImGui::SetNextWindowSize(ImVec2(300, 400), ImGuiCond_FirstUseEver);
    ImGui::Begin("Inspector");

    SceneCamera& cam = m_Scene.GetActiveCamera();

    if (m_PreviewMode == PreviewMode::Primitive)
    {
        ImGui::Text("Primitive");
        ImGui::Combo("Type", &m_CurrentPrimitive, primitive_names, PRIMITIVE_COUNT);
    }
    else if (m_PreviewMode == PreviewMode::Model)
    {
        ImGui::Text("Model: %s", m_PreviewFileName.c_str());
        ImGui::Text("Meshes: %d", (int)m_LoadedModel.meshes.size());
    }
    else if (m_PreviewMode == PreviewMode::Scene)
    {
        int selectedIndex = m_Scene.GetSelectedIndex();
        if (selectedIndex >= 0 && selectedIndex < (int)m_Scene.GetData().objects.size())
        {
            SceneObject& obj = m_Scene.GetData().objects[selectedIndex];
            
            ImGui::Text("Object: %s", obj.name.c_str());
            ImGui::Text("Type: %s", obj.type.c_str());
            
            char nameBuf[256];
            strcpy_s(nameBuf, obj.name.c_str());
            if (ImGui::InputText("Name", nameBuf, 256))
            {
                obj.name = nameBuf;
                m_Scene.SetDirty(true);
            }
            
            ImGui::Checkbox("Visible", &obj.visible);
            
            if (!obj.IsCamera())
            {
                ImGui::Separator();
                ImGui::Text("Transform");
                
                float oldPos[3], oldRot[3], oldScale[3];
                for (int i = 0; i < 3; i++)
                {
                    oldPos[i] = obj.transform.position[i];
                    oldRot[i] = obj.transform.rotation[i];
                    oldScale[i] = obj.transform.scale[i];
                }
                
                bool posChanged = ImGui::DragFloat3("Position", obj.transform.position, 0.1f);
                bool rotChanged = ImGui::DragFloat3("Rotation", obj.transform.rotation, 1.0f);
                bool scaleChanged = ImGui::DragFloat3("Scale", obj.transform.scale, 0.1f);
                
                if (posChanged || rotChanged || scaleChanged)
                {
                    m_Scene.SetDirty(true);
                }
                
                ImGui::Separator();
                ImGui::Text("Material");
                if (ImGui::ColorEdit3("Color", obj.material.color))
                    m_Scene.SetDirty(true);
                
                ImGui::Text("Texture: %s", obj.material.diffuseTexture.empty() ? "None" : obj.material.diffuseTexture.c_str());
                if (ImGui::Button("Test Texture"))
                {
                    obj.material.diffuseTexture = "##checker##";
                    m_Scene.SetDirty(true);
                }
                ImGui::SameLine();
                if (ImGui::Button("Browse..."))
                {
                    std::string path = OpenFileBrowser("Image Files\0*.bmp;*.png;*.jpg;*.tga\0BMP Files\0*.bmp\0All Files\0*.*\0");
                    if (!path.empty())
                    {
                        obj.material.diffuseTexture = path;
                        m_Scene.SetDirty(true);
                    }
                }
                ImGui::SameLine();
                if (ImGui::Button("Clear"))
                {
                    obj.material.diffuseTexture = "";
                    m_Scene.SetDirty(true);
                }
                
                if (ImGui::DragFloat2("UV Scale", obj.material.uvScale, 0.1f))
                    m_Scene.SetDirty(true);
                if (ImGui::DragFloat2("UV Offset", obj.material.uvOffset, 0.1f))
                    m_Scene.SetDirty(true);
            }
        }
        else
        {
            ImGui::Text("Scene: %s", m_Scene.GetData().name.c_str());
            ImGui::Text("Objects: %d", (int)m_Scene.GetData().objects.size());
            ImGui::Text("Cameras: %d", m_Scene.GetCameraCount());
            if (m_Scene.IsDirty())
            {
                ImGui::TextColored(ImVec4(1.0f, 0.5f, 0.0f, 1.0f), "* Unsaved changes");
            }
        }
    }
    else if (m_PreviewMode == PreviewMode::Text)
    {
        ImGui::Text("File: %s", m_PreviewFileName.c_str());
    }

    ImGui::Separator();
    ImGui::Text("Camera Controls");
    if (ImGui::DragFloat("Distance", &cam.distance, 0.1f, 1.0f, 50.0f))
        m_Scene.SetDirty(true);
    if (ImGui::DragFloat("Rotation X", &cam.rotX, 1.0f))
    {
        while (cam.rotX < 0.0f) cam.rotX += 360.0f;
        while (cam.rotX >= 360.0f) cam.rotX -= 360.0f;
        m_Scene.SetDirty(true);
    }
    if (ImGui::DragFloat("Rotation Y", &cam.rotY, 1.0f))
    {
        while (cam.rotY < 0.0f) cam.rotY += 360.0f;
        while (cam.rotY >= 360.0f) cam.rotY -= 360.0f;
        m_Scene.SetDirty(true);
    }
    if (ImGui::DragFloat3("Target", cam.target, 0.1f))
        m_Scene.SetDirty(true);

    ImGui::End();
}

void Editor::RenderSceneWindow()
{
    ImGui::SetNextWindowSize(ImVec2(250, 400), ImGuiCond_FirstUseEver);
    ImGui::Begin("Scene", &m_ShowSceneWindow);

    if (ImGui::BeginMenuBar())
    {
        if (ImGui::BeginMenu("File"))
        {
            if (ImGui::MenuItem("New"))
            {
                m_Scene.New();
                m_UndoSystem.Clear();
                m_PreviewMode = PreviewMode::Scene;
            }
            if (ImGui::MenuItem("Open..."))
            {
                std::string path = OpenFileBrowser("VerdantEngine Scene\0*.ve\0");
                if (!path.empty() && m_Scene.Load(path))
                {
                    m_UndoSystem.Clear();
                    m_PreviewMode = PreviewMode::Scene;
                }
            }
            if (ImGui::MenuItem("Save"))
            {
                if (m_Scene.GetFilePath().empty())
                {
                    std::string path = SaveFileBrowser("VerdantEngine Scene\0*.ve\0", "ve");
                    if (!path.empty())
                    {
                        if (path.substr(path.length() - 3) != ".ve")
                            path += ".ve";
                        m_Scene.Save(path);
                    }
                }
                else
                {
                    m_Scene.Save(m_Scene.GetFilePath());
                }
            }
            if (ImGui::MenuItem("Save As..."))
            {
                std::string path = SaveFileBrowser("VerdantEngine Scene\0*.ve\0", "ve");
                if (!path.empty())
                {
                    if (path.substr(path.length() - 3) != ".ve")
                        path += ".ve";
                    m_Scene.Save(path);
                }
            }
            ImGui::EndMenu();
        }
        ImGui::EndMenuBar();
    }

    ImGui::Text("Scene: %s", m_Scene.GetData().name.c_str());
    if (m_Scene.IsDirty())
    {
        ImGui::SameLine();
        ImGui::TextColored(ImVec4(1.0f, 0.5f, 0.0f, 1.0f), "*");
    }

    ImGui::Separator();

    if (ImGui::Button("Add Object"))
    {
        ImGui::OpenPopup("AddObjectPopup");
    }

    if (ImGui::BeginPopup("AddObjectPopup"))
    {
        for (int i = 0; i < 5; i++)
        {
            if (ImGui::Selectable(object_types[i]))
            {
                m_Scene.AddObject(object_types[i]);
                m_PreviewMode = PreviewMode::Scene;
            }
        }
        ImGui::Separator();
        if (ImGui::Selectable("Camera"))
        {
            m_Scene.AddCamera();
            m_PreviewMode = PreviewMode::Scene;
        }
        ImGui::EndPopup();
    }

    ImGui::SameLine();
    if (ImGui::Button("View Scene"))
    {
        m_PreviewMode = PreviewMode::Scene;
    }

    ImGui::Separator();

    ImGui::BeginChild("ObjectList", ImVec2(0, 0), true);
    
    std::function<void(int, int)> renderObject = [&](int index, int depth) {
        const auto& obj = m_Scene.GetData().objects[index];
        bool isSelected = m_Scene.IsSelected(index);
        
        std::string indent(depth * 2, ' ');
        std::string icon;
        if (obj.IsCamera()) icon = "[Cam] ";
        else icon = obj.visible ? "" : "[H] ";
        
        std::string label = indent + icon + obj.name;
        
        bool hasChildren = obj.HasChildren();
        bool nodeOpen = false;
        
        if (hasChildren)
        {
            ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_SpanAvailWidth;
            if (isSelected) flags |= ImGuiTreeNodeFlags_Selected;
            
            nodeOpen = ImGui::TreeNodeEx((void*)(intptr_t)index, flags, "%s", label.c_str());
        }
        else
        {
            if (ImGui::Selectable(label.c_str(), isSelected))
            {
                ImGuiIO& io = ImGui::GetIO();
                if (io.KeyCtrl)
                {
                    if (isSelected)
                        m_Scene.RemoveFromSelection(index);
                    else
                        m_Scene.AddToSelection(index);
                }
                else
                {
                    m_Scene.SetSelectedIndex(index);
                }
            }
        }
        
        if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(0))
        {
            m_Scene.FocusObject(index);
            m_Scene.SetSelectedIndex(index);
        }
        
        if (ImGui::BeginPopupContextItem())
        {
            if (ImGui::MenuItem("Focus"))
            {
                m_Scene.FocusObject(index);
                m_Scene.SetSelectedIndex(index);
            }
            if (ImGui::MenuItem("Duplicate"))
            {
                m_Scene.DuplicateObject(index);
            }
            if (ImGui::MenuItem("Delete"))
            {
                SceneObject objCopy = obj;
                auto action = std::make_unique<RemoveObjectAction>(&m_Scene.GetData(), objCopy, index);
                m_UndoSystem.ExecuteAction(std::move(action));
            }
            ImGui::Separator();
            if (ImGui::BeginMenu("Set Parent"))
            {
                for (int j = 0; j < (int)m_Scene.GetData().objects.size(); j++)
                {
                    if (j == index) continue;
                    if (m_Scene.IsAncestorOf(index, j)) continue;
                    
                    const auto& otherObj = m_Scene.GetData().objects[j];
                    bool isParent = (obj.parentIndex == j);
                    if (ImGui::MenuItem(otherObj.name.c_str(), nullptr, isParent))
                    {
                        if (!isParent)
                            m_Scene.SetParent(index, j);
                    }
                }
                if (ImGui::MenuItem("None (Root)", nullptr, obj.parentIndex < 0))
                {
                    m_Scene.Unparent(index);
                }
                ImGui::EndMenu();
            }
            ImGui::EndPopup();
        }
        
        if (hasChildren && nodeOpen)
        {
            for (int childIdx : obj.children)
            {
                renderObject(childIdx, depth + 1);
            }
            ImGui::TreePop();
        }
    };
    
    for (int i = 0; i < (int)m_Scene.GetData().objects.size(); i++)
    {
        if (m_Scene.GetData().objects[i].parentIndex < 0)
        {
            renderObject(i, 0);
        }
    }
    
    ImGui::EndChild();
    
    int selectionCount = m_Scene.GetSelectionCount();
    if (selectionCount > 1)
    {
        ImGui::Text("Selected: %d objects", selectionCount);
    }

    ImGui::End();
}

void Editor::UpdateSceneModel()
{
    m_LoadedModel.name = m_Scene.GetData().name;
    m_LoadedModel.version = "1.0";
    m_LoadedModel.meshes.clear();

    for (const auto& obj : m_Scene.GetData().objects)
    {
        if (!obj.visible) continue;
        if (obj.IsCamera()) continue;
        
        MeshData mesh;
        mesh.name = obj.name;
        mesh.type = obj.type;
        mesh.transform = obj.transform;
        mesh.material = obj.material;
        m_LoadedModel.meshes.push_back(mesh);
    }
}

void Editor::RenderAssetBrowserWindow()
{
    ImGui::SetNextWindowSize(ImVec2(400, 300), ImGuiCond_FirstUseEver);
    ImGui::Begin("Asset Browser");

    if (ImGui::Button("Import"))
    {
        ImGui::OpenPopup("ImportPopup");
    }

    if (ImGui::BeginPopup("ImportPopup"))
    {
        if (ImGui::Selectable("Import File"))
        {
            ImportFile();
            ImGui::CloseCurrentPopup();
        }
        if (ImGui::Selectable("Import Folder"))
        {
            ImportFolder();
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }

    ImGui::SameLine();

    const char* viewModes[] = { "List", "Tile", "Icon" };
    int currentViewMode = static_cast<int>(m_ViewMode);
    ImGui::SetNextItemWidth(80);
    if (ImGui::Combo("##ViewMode", &currentViewMode, viewModes, 3))
    {
        m_ViewMode = static_cast<AssetViewMode>(currentViewMode);
    }

    if (m_ViewMode == AssetViewMode::Tile || m_ViewMode == AssetViewMode::Icon)
    {
        ImGui::SameLine();
        ImGui::SetNextItemWidth(100);
        ImGui::SliderFloat("##IconSize", &m_IconSize, 32.0f, 128.0f, "%.0f");
    }

    ImGui::SameLine();
    if (ImGui::Button("View Scene"))
    {
        m_PreviewMode = PreviewMode::Scene;
        m_PreviewFileName.clear();
        m_TextContent.clear();
    }

    ImGui::Separator();

    ImGui::Text("Path: %s", m_CurrentPath.c_str());

    if (m_CurrentPath != m_RootPath)
    {
        if (ImGui::Button(".."))
        {
            m_CurrentPath = fs::path(m_CurrentPath).parent_path().string();
            RefreshAssetList();
        }
    }

    ImGui::Separator();

    ImGui::BeginChild("AssetList", ImVec2(0, 0), true);

    switch (m_ViewMode)
    {
    case AssetViewMode::List:
        RenderAssetList();
        break;
    case AssetViewMode::Tile:
        RenderAssetTile();
        break;
    case AssetViewMode::Icon:
        RenderAssetIcon();
        break;
    }

    ImGui::EndChild();

    ImGui::End();
}

void Editor::RenderAssetList()
{
    for (int i = 0; i < (int)m_AssetItems.size(); i++)
    {
        const auto& item = m_AssetItems[i];
        bool isSelected = (m_SelectedItem == i);

        const char* icon = item.isDirectory ? ICON_FOLDER : ICON_FILE;
        std::string label = std::string(icon) + " " + item.name;

        ImGui::PushID(i);
        if (ImGui::Selectable(label.c_str(), isSelected))
        {
            m_SelectedItem = i;
        }

        if (!item.isDirectory && ImGui::BeginDragDropSource(ImGuiDragDropFlags_None))
        {
            ImGui::SetDragDropPayload("ASSET_FILE", item.path.c_str(), item.path.size() + 1);
            ImGui::Text("%s", item.name.c_str());
            ImGui::EndDragDropSource();
        }

        if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(0))
        {
            if (item.isDirectory)
            {
                m_CurrentPath = item.path;
                RefreshAssetList();
            }
            else
            {
                PreviewFile(item.path);
            }
        }
        ImGui::PopID();
    }
}

void Editor::RenderAssetTile()
{
    float windowWidth = ImGui::GetContentRegionAvail().x;
    int itemsPerRow = (int)(windowWidth / (m_IconSize + 16.0f));
    if (itemsPerRow < 1) itemsPerRow = 1;

    int column = 0;
    for (int i = 0; i < (int)m_AssetItems.size(); i++)
    {
        const auto& item = m_AssetItems[i];
        bool isSelected = (m_SelectedItem == i);

        ImGui::BeginGroup();

        ImVec2 btnSize(m_IconSize, m_IconSize);
        ImGui::PushStyleColor(ImGuiCol_Button, isSelected ? ImVec4(0.3f, 0.5f, 0.8f, 1.0f) : ImVec4(0.2f, 0.2f, 0.2f, 1.0f));
        
        const char* icon = item.isDirectory ? ICON_FOLDER_LARGE : ICON_FILE_LARGE;
        std::string btnId = std::string(icon) + "##" + std::to_string(i);
        
        ImGui::PushID(i);
        if (ImGui::Button(btnId.c_str(), btnSize))
        {
            m_SelectedItem = i;
        }

        if (!item.isDirectory && ImGui::BeginDragDropSource(ImGuiDragDropFlags_None))
        {
            ImGui::SetDragDropPayload("ASSET_FILE", item.path.c_str(), item.path.size() + 1);
            ImGui::Text("%s", item.name.c_str());
            ImGui::EndDragDropSource();
        }

        if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(0))
        {
            if (item.isDirectory)
            {
                m_CurrentPath = item.path;
                RefreshAssetList();
            }
            else
            {
                PreviewFile(item.path);
            }
        }
        ImGui::PopID();

        ImGui::PopStyleColor();

        ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + m_IconSize);
        ImGui::TextWrapped("%s", item.name.c_str());
        ImGui::PopTextWrapPos();

        ImGui::EndGroup();

        column++;
        if (column < itemsPerRow && i < (int)m_AssetItems.size() - 1)
        {
            ImGui::SameLine();
        }
        else
        {
            column = 0;
        }
    }
}

void Editor::RenderAssetIcon()
{
    float windowWidth = ImGui::GetContentRegionAvail().x;
    int itemsPerRow = (int)(windowWidth / (m_IconSize + 16.0f));
    if (itemsPerRow < 1) itemsPerRow = 1;

    int column = 0;
    for (int i = 0; i < (int)m_AssetItems.size(); i++)
    {
        const auto& item = m_AssetItems[i];
        bool isSelected = (m_SelectedItem == i);

        ImGui::BeginGroup();

        ImVec2 btnSize(m_IconSize, m_IconSize);
        
        ImU32 bgColor = item.isDirectory ? IM_COL32(80, 120, 180, 255) : IM_COL32(100, 100, 100, 255);
        if (isSelected) bgColor = IM_COL32(60, 140, 220, 255);

        ImDrawList* drawList = ImGui::GetWindowDrawList();
        ImVec2 p = ImGui::GetCursorScreenPos();
        ImVec2 pMax(p.x + m_IconSize, p.y + m_IconSize);

        drawList->AddRectFilled(p, pMax, bgColor, 8.0f);
        
        ImGui::PushID(i);
        ImGui::InvisibleButton("##icon", btnSize);

        if (ImGui::IsItemClicked())
        {
            m_SelectedItem = i;
        }

        if (!item.isDirectory && ImGui::BeginDragDropSource(ImGuiDragDropFlags_None))
        {
            ImGui::SetDragDropPayload("ASSET_FILE", item.path.c_str(), item.path.size() + 1);
            ImGui::Text("%s", item.name.c_str());
            ImGui::EndDragDropSource();
        }

        if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(0))
        {
            if (item.isDirectory)
            {
                m_CurrentPath = item.path;
                RefreshAssetList();
            }
            else
            {
                PreviewFile(item.path);
            }
        }
        ImGui::PopID();

        ImVec2 textSize = ImGui::CalcTextSize(item.isDirectory ? ICON_FOLDER_LARGE : ICON_FILE_LARGE);
        ImVec2 textPos(p.x + (m_IconSize - textSize.x) * 0.5f, p.y + (m_IconSize - textSize.y) * 0.5f);
        drawList->AddText(textPos, IM_COL32(255, 255, 255, 255), item.isDirectory ? ICON_FOLDER_LARGE : ICON_FILE_LARGE);

        ImGui::SetCursorPosY(ImGui::GetCursorPosY() + m_IconSize);

        ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + m_IconSize);
        ImGui::TextWrapped("%s", item.name.c_str());
        ImGui::PopTextWrapPos();

        ImGui::EndGroup();

        column++;
        if (column < itemsPerRow && i < (int)m_AssetItems.size() - 1)
        {
            ImGui::SameLine();
        }
        else
        {
            column = 0;
        }
    }
}

void Editor::RefreshAssetList()
{
    m_AssetItems.clear();
    m_SelectedItem = -1;

    try
    {
        for (const auto& entry : fs::directory_iterator(m_CurrentPath))
        {
            AssetItem item;
            item.name = entry.path().filename().string();
            item.path = entry.path().string();
            item.isDirectory = entry.is_directory();
            m_AssetItems.push_back(item);
        }
    }
    catch (...)
    {
    }
}

void Editor::ImportFile()
{
    std::string filePath = OpenFileBrowser();
    if (!filePath.empty())
    {
        fs::path srcPath(filePath);
        fs::path destPath = fs::path(m_CurrentPath) / srcPath.filename();

        try
        {
            fs::copy_file(srcPath, destPath, fs::copy_options::overwrite_existing);
            RefreshAssetList();
        }
        catch (...)
        {
        }
    }
}

void Editor::ImportFolder()
{
    std::string folderPath = OpenFolderBrowser();
    if (!folderPath.empty())
    {
        fs::path srcPath(folderPath);
        fs::path destPath = fs::path(m_CurrentPath) / srcPath.filename();

        try
        {
            fs::copy(srcPath, destPath, fs::copy_options::recursive | fs::copy_options::overwrite_existing);
            RefreshAssetList();
        }
        catch (...)
        {
        }
    }
}

void Editor::PreviewFile(const std::string& path)
{
    fs::path p(path);
    m_PreviewFileName = p.filename().string();

    if (JsonModelLoader::IsModelFile(path))
    {
        if (JsonModelLoader::Load(path, m_LoadedModel))
        {
            m_PreviewMode = PreviewMode::Model;
        }
        else
        {
            LoadTextFile(path);
            m_PreviewMode = PreviewMode::Text;
        }
    }
    else if (p.extension() == ".ve")
    {
        if (m_Scene.Load(path))
        {
            m_UndoSystem.Clear();
            m_PreviewMode = PreviewMode::Scene;
        }
        else
        {
            LoadTextFile(path);
            m_PreviewMode = PreviewMode::Text;
        }
    }
    else
    {
        LoadTextFile(path);
        m_PreviewMode = PreviewMode::Text;
    }
}

void Editor::LoadTextFile(const std::string& path)
{
    std::ifstream file(path);
    if (file.is_open())
    {
        std::stringstream buffer;
        buffer << file.rdbuf();
        m_TextContent = buffer.str();
        file.close();
    }
    else
    {
        m_TextContent = "Unable to open file: " + path;
    }
}
