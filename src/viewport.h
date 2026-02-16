#pragma once

#include <windows.h>
#include <GL/gl.h>
#include <string>
#include <vector>
#include "json_model.h"
#include "gizmo.h"

class Viewport
{
public:
    void Init();
    void Cleanup();
    void Resize(int width, int height);
    void Render(int primitiveType, float cameraDistance, float cameraRotX, float cameraRotY);
    void RenderModel(const ModelData& model, float cameraDistance, float cameraRotX, float cameraRotY, float targetX = 0.0f, float targetY = 0.0f, float targetZ = 0.0f);
    void RenderModelWithGrid(const ModelData& model, float cameraDistance, float cameraRotX, float cameraRotY, float targetX, float targetY, float targetZ, bool showGrid);
    void RenderModelWithGridAndGizmo(const ModelData& model, Gizmo& gizmo, float cameraDistance, float cameraRotX, float cameraRotY, float targetX, float targetY, float targetZ, bool showGrid);
    void RenderGizmo(Gizmo& gizmo, float cameraDistance, float cameraRotX, float cameraRotY, float targetX, float targetY, float targetZ);
    GLuint GetTexture() const { return m_Texture; }
    int GetWidth() const { return m_Width; }
    int GetHeight() const { return m_Height; }

private:
    GLuint m_FBO = 0;
    GLuint m_Texture = 0;
    GLuint m_DepthBuffer = 0;
    int m_Width = 800;
    int m_Height = 600;

    void SetupProjection();
    void SetupCamera(float distance, float rotX, float rotY, float targetX = 0.0f, float targetY = 0.0f, float targetZ = 0.0f);
    void SetupLighting();
    void DrawMesh(const MeshData& mesh);
    void DrawGrid();
};
