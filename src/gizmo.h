#pragma once

enum class GizmoMode
{
    None,
    Translate,
    Rotate,
    Scale
};

enum class GizmoAxis
{
    None = 0,
    X = 1,
    Y = 2,
    Z = 3,
    XY = 4,
    XZ = 5,
    YZ = 6,
    XYZ = 7
};

struct GizmoCamera
{
    float distance = 5.0f;
    float rotX = 30.0f;
    float rotY = 45.0f;
    float target[3] = { 0.0f, 0.0f, 0.0f };
    float fov = 45.0f;
    int viewportWidth = 800;
    int viewportHeight = 600;
};

class Gizmo
{
public:
    Gizmo();
    
    void SetMode(GizmoMode mode) { m_Mode = mode; }
    GizmoMode GetMode() const { return m_Mode; }
    
    void SetPosition(float x, float y, float z);
    void GetPosition(float& x, float& y, float& z) const;
    void SetScale(float scale) { m_Scale = scale; }
    
    void SetHoveredAxis(GizmoAxis axis) { m_HoveredAxis = axis; }
    GizmoAxis GetHoveredAxis() const { return m_HoveredAxis; }
    void SetSelectedAxis(GizmoAxis axis) { m_SelectedAxis = axis; }
    GizmoAxis GetSelectedAxis() const { return m_SelectedAxis; }
    
    void Render();
    
    GizmoAxis PickAxis(float screenX, float screenY, const GizmoCamera& camera);
    
    void BeginDrag(GizmoAxis axis);
    void UpdateDrag(float dx, float dy, const GizmoCamera& camera);
    void EndDrag();
    bool IsDragging() const { return m_IsDragging; }
    
    float* GetDeltaTransform() { return m_DeltaTransform; }
    
    void WorldToScreen(float worldX, float worldY, float worldZ, 
                       const GizmoCamera& camera,
                       float& screenX, float& screenY, float& screenScale);
    
private:
    GizmoMode m_Mode = GizmoMode::Translate;
    float m_Position[3] = { 0.0f, 0.0f, 0.0f };
    float m_Scale = 1.0f;
    GizmoAxis m_HoveredAxis = GizmoAxis::None;
    GizmoAxis m_SelectedAxis = GizmoAxis::None;
    bool m_IsDragging = false;
    float m_DeltaTransform[3] = { 0.0f, 0.0f, 0.0f };
    
    void RenderTranslateGizmo();
    void RenderRotateGizmo();
    void RenderScaleGizmo();
    void DrawAxis(float length, int axis, float r, float g, float b, bool hovered);
    void DrawArrowHead(float length, int axis, bool hovered);
    void DrawCircle(int axis, float r, float g, float b, bool hovered);
    void DrawPlaneHandle(int plane, float r, float g, float b, bool hovered);
    
    void GetAxisScreenDirection(int axis, const GizmoCamera& camera, float& dirX, float& dirY);
};
