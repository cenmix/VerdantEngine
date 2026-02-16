#include "gizmo.h"
#include <windows.h>
#include <GL/gl.h>
#include <cmath>
#include <utility>

Gizmo::Gizmo()
{
}

void Gizmo::SetPosition(float x, float y, float z)
{
    m_Position[0] = x;
    m_Position[1] = y;
    m_Position[2] = z;
}

void Gizmo::GetPosition(float& x, float& y, float& z) const
{
    x = m_Position[0];
    y = m_Position[1];
    z = m_Position[2];
}

void Gizmo::WorldToScreen(float worldX, float worldY, float worldZ, 
                          const GizmoCamera& camera,
                          float& screenX, float& screenY, float& screenScale)
{
    float vx = worldX - camera.target[0];
    float vy = worldY - camera.target[1];
    float vz = worldZ - camera.target[2];
    
    float rotYRad = camera.rotY * 3.14159f / 180.0f;
    float rotXRad = camera.rotX * 3.14159f / 180.0f;
    
    float cosY = cosf(rotYRad);
    float sinY = sinf(rotYRad);
    float cosX = cosf(rotXRad);
    float sinX = sinf(rotXRad);
    
    float v1x = vx * cosY + vz * sinY;
    float v1y = vy;
    float v1z = -vx * sinY + vz * cosY;
    
    float v2x = v1x;
    float v2y = v1y * cosX - v1z * sinX;
    float v2z = v1y * sinX + v1z * cosX;
    
    float eyeX = v2x;
    float eyeY = v2y;
    float eyeZ = v2z - camera.distance;
    
    if (eyeZ >= -0.1f) eyeZ = -0.1f;
    
    float fovRad = camera.fov * 3.14159f / 180.0f;
    float f = 1.0f / tanf(fovRad * 0.5f);
    
    float aspect = (float)camera.viewportWidth / (float)camera.viewportHeight;
    
    float ndcX = -(eyeX * f / aspect) / eyeZ;
    float ndcY = -(eyeY * f) / eyeZ;
    
    screenX = (ndcX + 1.0f) * 0.5f * camera.viewportWidth;
    screenY = (1.0f - ndcY) * 0.5f * camera.viewportHeight;
    
    screenScale = m_Scale * f / (-eyeZ) * camera.viewportHeight * 0.5f;
}

void Gizmo::GetAxisScreenDirection(int axis, const GizmoCamera& camera, float& dirX, float& dirY)
{
    float rotYRad = camera.rotY * 3.14159f / 180.0f;
    float rotXRad = camera.rotX * 3.14159f / 180.0f;
    
    float cosY = cosf(rotYRad);
    float sinY = sinf(rotYRad);
    float cosX = cosf(rotXRad);
    float sinX = sinf(rotXRad);
    
    float ax = 0, ay = 0, az = 0;
    if (axis == 0) ax = 1.0f;
    else if (axis == 1) ay = 1.0f;
    else az = 1.0f;
    
    float v1x = ax * cosY + az * sinY;
    float v1y = ay;
    float v1z = -ax * sinY + az * cosY;
    
    float v2x = v1x;
    float v2y = v1y * cosX - v1z * sinX;
    float v2z = v1y * sinX + v1z * cosX;
    
    float eyeX = v2x;
    float eyeY = v2y;
    float eyeZ = v2z - camera.distance;
    
    float fovRad = camera.fov * 3.14159f / 180.0f;
    float f = 1.0f / tanf(fovRad * 0.5f);
    
    float aspect = (float)camera.viewportWidth / (float)camera.viewportHeight;
    
    dirX = -(eyeX * f / aspect) / eyeZ;
    dirY = (eyeY * f) / eyeZ;
}

void Gizmo::Render()
{
    glDisable(GL_LIGHTING);
    
    glPushMatrix();
    glTranslatef(m_Position[0], m_Position[1], m_Position[2]);
    glScalef(m_Scale, m_Scale, m_Scale);
    
    glLineWidth(3.0f);
    
    switch (m_Mode)
    {
    case GizmoMode::Translate:
        RenderTranslateGizmo();
        break;
    case GizmoMode::Rotate:
        RenderRotateGizmo();
        break;
    case GizmoMode::Scale:
        RenderScaleGizmo();
        break;
    default:
        break;
    }
    
    glLineWidth(1.0f);
    glPopMatrix();
    
    glEnable(GL_LIGHTING);
}

void Gizmo::RenderTranslateGizmo()
{
    float length = 1.0f;
    
    DrawAxis(length, 0, 1.0f, 0.0f, 0.0f, m_HoveredAxis == GizmoAxis::X || m_SelectedAxis == GizmoAxis::X);
    DrawAxis(length, 1, 0.0f, 1.0f, 0.0f, m_HoveredAxis == GizmoAxis::Y || m_SelectedAxis == GizmoAxis::Y);
    DrawAxis(length, 2, 0.0f, 0.0f, 1.0f, m_HoveredAxis == GizmoAxis::Z || m_SelectedAxis == GizmoAxis::Z);
    
    DrawArrowHead(length, 0, m_HoveredAxis == GizmoAxis::X || m_SelectedAxis == GizmoAxis::X);
    DrawArrowHead(length, 1, m_HoveredAxis == GizmoAxis::Y || m_SelectedAxis == GizmoAxis::Y);
    DrawArrowHead(length, 2, m_HoveredAxis == GizmoAxis::Z || m_SelectedAxis == GizmoAxis::Z);
    
    DrawPlaneHandle(0, 1.0f, 0.5f, 0.0f, m_HoveredAxis == GizmoAxis::XY || m_SelectedAxis == GizmoAxis::XY);
    DrawPlaneHandle(1, 1.0f, 0.0f, 0.5f, m_HoveredAxis == GizmoAxis::XZ || m_SelectedAxis == GizmoAxis::XZ);
    DrawPlaneHandle(2, 0.0f, 1.0f, 0.5f, m_HoveredAxis == GizmoAxis::YZ || m_SelectedAxis == GizmoAxis::YZ);
}

void Gizmo::RenderRotateGizmo()
{
    DrawCircle(0, 1.0f, 0.0f, 0.0f, m_HoveredAxis == GizmoAxis::X || m_SelectedAxis == GizmoAxis::X);
    DrawCircle(1, 0.0f, 1.0f, 0.0f, m_HoveredAxis == GizmoAxis::Y || m_SelectedAxis == GizmoAxis::Y);
    DrawCircle(2, 0.0f, 0.0f, 1.0f, m_HoveredAxis == GizmoAxis::Z || m_SelectedAxis == GizmoAxis::Z);
}

void Gizmo::RenderScaleGizmo()
{
    float length = 1.0f;
    
    DrawAxis(length, 0, 1.0f, 0.0f, 0.0f, m_HoveredAxis == GizmoAxis::X || m_SelectedAxis == GizmoAxis::X);
    DrawAxis(length, 1, 0.0f, 1.0f, 0.0f, m_HoveredAxis == GizmoAxis::Y || m_SelectedAxis == GizmoAxis::Y);
    DrawAxis(length, 2, 0.0f, 0.0f, 1.0f, m_HoveredAxis == GizmoAxis::Z || m_SelectedAxis == GizmoAxis::Z);
    
    glPointSize(12.0f);
    glBegin(GL_POINTS);
    
    if (m_HoveredAxis == GizmoAxis::X || m_SelectedAxis == GizmoAxis::X)
        glColor3f(1.0f, 1.0f, 1.0f);
    else
        glColor3f(1.0f, 0.0f, 0.0f);
    glVertex3f(length, 0.0f, 0.0f);
    
    if (m_HoveredAxis == GizmoAxis::Y || m_SelectedAxis == GizmoAxis::Y)
        glColor3f(1.0f, 1.0f, 1.0f);
    else
        glColor3f(0.0f, 1.0f, 0.0f);
    glVertex3f(0.0f, length, 0.0f);
    
    if (m_HoveredAxis == GizmoAxis::Z || m_SelectedAxis == GizmoAxis::Z)
        glColor3f(1.0f, 1.0f, 1.0f);
    else
        glColor3f(0.0f, 0.0f, 1.0f);
    glVertex3f(0.0f, 0.0f, length);
    
    glEnd();
    glPointSize(1.0f);
    
    DrawPlaneHandle(0, 1.0f, 0.5f, 0.0f, m_HoveredAxis == GizmoAxis::XY || m_SelectedAxis == GizmoAxis::XY);
    DrawPlaneHandle(1, 1.0f, 0.0f, 0.5f, m_HoveredAxis == GizmoAxis::XZ || m_SelectedAxis == GizmoAxis::XZ);
    DrawPlaneHandle(2, 0.0f, 1.0f, 0.5f, m_HoveredAxis == GizmoAxis::YZ || m_SelectedAxis == GizmoAxis::YZ);
}

void Gizmo::DrawAxis(float length, int axis, float r, float g, float b, bool hovered)
{
    if (hovered)
    {
        glColor3f(1.0f, 1.0f, 1.0f);
        glLineWidth(5.0f);
    }
    else
    {
        glColor3f(r, g, b);
        glLineWidth(3.0f);
    }
    
    glBegin(GL_LINES);
    glVertex3f(0.0f, 0.0f, 0.0f);
    
    if (axis == 0) glVertex3f(length, 0.0f, 0.0f);
    else if (axis == 1) glVertex3f(0.0f, length, 0.0f);
    else glVertex3f(0.0f, 0.0f, length);
    
    glEnd();
    glLineWidth(3.0f);
}

void Gizmo::DrawArrowHead(float length, int axis, bool hovered)
{
    float headSize = 0.15f;
    float headPos = length;
    
    glPushMatrix();
    
    if (axis == 0)
    {
        glTranslatef(headPos, 0.0f, 0.0f);
        glRotatef(-90.0f, 0.0f, 0.0f, 1.0f);
    }
    else if (axis == 1)
    {
        glTranslatef(0.0f, headPos, 0.0f);
    }
    else
    {
        glTranslatef(0.0f, 0.0f, headPos);
        glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
    }
    
    glBegin(GL_TRIANGLES);
    
    if (hovered)
        glColor3f(1.0f, 1.0f, 1.0f);
    else if (axis == 0)
        glColor3f(1.0f, 0.0f, 0.0f);
    else if (axis == 1)
        glColor3f(0.0f, 1.0f, 0.0f);
    else
        glColor3f(0.0f, 0.0f, 1.0f);
    
    glVertex3f(0.0f, headSize, 0.0f);
    glVertex3f(-headSize * 0.5f, 0.0f, headSize * 0.5f);
    glVertex3f(headSize * 0.5f, 0.0f, headSize * 0.5f);
    
    glVertex3f(0.0f, headSize, 0.0f);
    glVertex3f(headSize * 0.5f, 0.0f, -headSize * 0.5f);
    glVertex3f(-headSize * 0.5f, 0.0f, -headSize * 0.5f);
    
    glVertex3f(0.0f, headSize, 0.0f);
    glVertex3f(-headSize * 0.5f, 0.0f, -headSize * 0.5f);
    glVertex3f(-headSize * 0.5f, 0.0f, headSize * 0.5f);
    
    glVertex3f(0.0f, headSize, 0.0f);
    glVertex3f(headSize * 0.5f, 0.0f, headSize * 0.5f);
    glVertex3f(headSize * 0.5f, 0.0f, -headSize * 0.5f);
    
    glEnd();
    
    glPopMatrix();
}

void Gizmo::DrawCircle(int axis, float r, float g, float b, bool hovered)
{
    if (hovered)
    {
        glColor3f(1.0f, 1.0f, 1.0f);
        glLineWidth(5.0f);
    }
    else
    {
        glColor3f(r, g, b);
        glLineWidth(3.0f);
    }
    
    float radius = 1.0f;
    int segments = 64;
    
    glBegin(GL_LINE_LOOP);
    
    for (int i = 0; i < segments; i++)
    {
        float angle = 2.0f * 3.14159f * (float)i / (float)segments;
        float x = cosf(angle) * radius;
        float y = sinf(angle) * radius;
        
        if (axis == 0) glVertex3f(0.0f, x, y);
        else if (axis == 1) glVertex3f(x, 0.0f, y);
        else glVertex3f(x, y, 0.0f);
    }
    
    glEnd();
    glLineWidth(3.0f);
}

void Gizmo::DrawPlaneHandle(int plane, float r, float g, float b, bool hovered)
{
    float size = 0.2f;
    float offset = 0.3f;
    
    if (hovered)
        glColor4f(1.0f, 1.0f, 1.0f, 0.8f);
    else
        glColor4f(r, g, b, 0.5f);
    
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    
    glBegin(GL_QUADS);
    
    if (plane == 0)
    {
        glVertex3f(offset, offset, 0.0f);
        glVertex3f(offset + size, offset, 0.0f);
        glVertex3f(offset + size, offset + size, 0.0f);
        glVertex3f(offset, offset + size, 0.0f);
    }
    else if (plane == 1)
    {
        glVertex3f(offset, 0.0f, offset);
        glVertex3f(offset + size, 0.0f, offset);
        glVertex3f(offset + size, 0.0f, offset + size);
        glVertex3f(offset, 0.0f, offset + size);
    }
    else
    {
        glVertex3f(0.0f, offset, offset);
        glVertex3f(0.0f, offset + size, offset);
        glVertex3f(0.0f, offset + size, offset + size);
        glVertex3f(0.0f, offset, offset + size);
    }
    
    glEnd();
    glDisable(GL_BLEND);
}

GizmoAxis Gizmo::PickAxis(float screenX, float screenY, const GizmoCamera& camera)
{
    float gizmoScreenX, gizmoScreenY, gizmoScreenScale;
    WorldToScreen(m_Position[0], m_Position[1], m_Position[2], camera, 
                  gizmoScreenX, gizmoScreenY, gizmoScreenScale);
    
    float dx = screenX - gizmoScreenX;
    float dy = screenY - gizmoScreenY;
    
    float distFromCenter = sqrtf(dx * dx + dy * dy);
    if (distFromCenter > gizmoScreenScale * 2.0f)
    {
        return GizmoAxis::None;
    }
    
    float xDirX, xDirY;
    float yDirX, yDirY;
    float zDirX, zDirY;
    GetAxisScreenDirection(0, camera, xDirX, xDirY);
    GetAxisScreenDirection(1, camera, yDirX, yDirY);
    GetAxisScreenDirection(2, camera, zDirX, zDirY);
    
    float axisLength = gizmoScreenScale;
    float axisThreshold = gizmoScreenScale * 0.4f;
    
    float xScreenX = xDirX * axisLength;
    float xScreenY = xDirY * axisLength;
    
    float yScreenX = yDirX * axisLength;
    float yScreenY = yDirY * axisLength;
    
    float zScreenX = zDirX * axisLength;
    float zScreenY = zDirY * axisLength;
    
    auto pointToSegmentDist = [](float px, float py, float x1, float y1, float x2, float y2) -> float {
        float ddx = x2 - x1;
        float ddy = y2 - y1;
        float len2 = ddx * ddx + ddy * ddy;
        if (len2 < 0.0001f) return sqrtf((px - x1) * (px - x1) + (py - y1) * (py - y1));
        float t = (std::max)(0.0f, (std::min)(1.0f, ((px - x1) * ddx + (py - y1) * ddy) / len2));
        float projX = x1 + t * ddx;
        float projY = y1 + t * ddy;
        return sqrtf((px - projX) * (px - projX) + (py - projY) * (py - projY));
    };
    
    float distX = pointToSegmentDist(dx, dy, 0, 0, xScreenX, xScreenY);
    float distY = pointToSegmentDist(dx, dy, 0, 0, yScreenX, yScreenY);
    float distZ = pointToSegmentDist(dx, dy, 0, 0, zScreenX, zScreenY);
    
    if (m_Mode == GizmoMode::Translate || m_Mode == GizmoMode::Scale)
    {
        float planeThreshold = gizmoScreenScale * 0.4f;
        
        float xyPx = (xScreenX + yScreenX) * 0.4f;
        float xyPy = (xScreenY + yScreenY) * 0.4f;
        
        float xzPx = (xScreenX + zScreenX) * 0.4f;
        float xzPy = (xScreenY + zScreenY) * 0.4f;
        
        float yzPx = (yScreenX + zScreenX) * 0.4f;
        float yzPy = (yScreenY + zScreenY) * 0.4f;
        
        if (fabsf(dx - xyPx) < planeThreshold && fabsf(dy - xyPy) < planeThreshold)
            return GizmoAxis::XY;
        if (fabsf(dx - xzPx) < planeThreshold && fabsf(dy - xzPy) < planeThreshold)
            return GizmoAxis::XZ;
        if (fabsf(dx - yzPx) < planeThreshold && fabsf(dy - yzPy) < planeThreshold)
            return GizmoAxis::YZ;
    }
    
    if (m_Mode == GizmoMode::Rotate)
    {
        float circleRadius = gizmoScreenScale * 0.8f;
        float ringThreshold = axisThreshold * 1.5f;
        
        if (fabsf(distFromCenter - circleRadius) < ringThreshold)
        {
            float angle = atan2f(dy, dx) * 180.0f / 3.14159f;
            
            float xAngle = atan2f(xScreenY, xScreenX) * 180.0f / 3.14159f;
            float yAngle = atan2f(yScreenY, yScreenX) * 180.0f / 3.14159f;
            float zAngle = atan2f(zScreenY, zScreenX) * 180.0f / 3.14159f;
            
            auto angleDiff = [](float a, float b) -> float {
                float diff = fabsf(a - b);
                return (std::min)(diff, 360.0f - diff);
            };
            
            if (angleDiff(angle, xAngle) < 45.0f) return GizmoAxis::X;
            if (angleDiff(angle, yAngle) < 45.0f) return GizmoAxis::Y;
            if (angleDiff(angle, zAngle) < 45.0f) return GizmoAxis::Z;
        }
    }
    
    float minDist = axisThreshold;
    GizmoAxis bestAxis = GizmoAxis::None;
    
    if (distX < minDist) { minDist = distX; bestAxis = GizmoAxis::X; }
    if (distY < minDist) { minDist = distY; bestAxis = GizmoAxis::Y; }
    if (distZ < minDist) { minDist = distZ; bestAxis = GizmoAxis::Z; }
    
    return bestAxis;
}

void Gizmo::BeginDrag(GizmoAxis axis)
{
    m_SelectedAxis = axis;
    m_IsDragging = true;
    m_DeltaTransform[0] = 0.0f;
    m_DeltaTransform[1] = 0.0f;
    m_DeltaTransform[2] = 0.0f;
}

void Gizmo::UpdateDrag(float dx, float dy, const GizmoCamera& camera)
{
    if (!m_IsDragging) return;
    
    float rotYRad = -camera.rotY * 3.14159f / 180.0f;
    float rotXRad = -camera.rotX * 3.14159f / 180.0f;
    
    float cosY = cosf(rotYRad);
    float sinY = sinf(rotYRad);
    float cosX = cosf(rotXRad);
    float sinX = sinf(rotXRad);
    
    switch (m_Mode)
    {
    case GizmoMode::Translate:
        {
            float moveSpeed = 0.01f;
            float screenMoveX = dx * moveSpeed;
            float screenMoveY = -dy * moveSpeed;
            
            float worldX = screenMoveX * cosY - screenMoveY * sinY * sinX;
            float worldY = screenMoveY * cosX;
            float worldZ = screenMoveX * sinY + screenMoveY * cosY * sinX;
            
            switch (m_SelectedAxis)
            {
            case GizmoAxis::X:
                m_DeltaTransform[0] += worldX;
                break;
            case GizmoAxis::Y:
                m_DeltaTransform[1] += worldY;
                break;
            case GizmoAxis::Z:
                m_DeltaTransform[2] += worldZ;
                break;
            case GizmoAxis::XY:
                m_DeltaTransform[0] += worldX;
                m_DeltaTransform[1] += worldY;
                break;
            case GizmoAxis::XZ:
                m_DeltaTransform[0] += worldX;
                m_DeltaTransform[2] += worldZ;
                break;
            case GizmoAxis::YZ:
                m_DeltaTransform[1] += worldY;
                m_DeltaTransform[2] += worldZ;
                break;
            case GizmoAxis::XYZ:
                m_DeltaTransform[0] += worldX;
                m_DeltaTransform[1] += worldY;
                m_DeltaTransform[2] += worldZ;
                break;
            default:
                break;
            }
        }
        break;
        
    case GizmoMode::Rotate:
        {
            float rotateAmount = dx * 2.0f;
            
            switch (m_SelectedAxis)
            {
            case GizmoAxis::X:
                m_DeltaTransform[0] += rotateAmount;
                break;
            case GizmoAxis::Y:
                m_DeltaTransform[1] += rotateAmount;
                break;
            case GizmoAxis::Z:
                m_DeltaTransform[2] += rotateAmount;
                break;
            default:
                break;
            }
        }
        break;
        
    case GizmoMode::Scale:
        {
            float scaleAmount = dx * 0.01f;
            
            switch (m_SelectedAxis)
            {
            case GizmoAxis::X:
                m_DeltaTransform[0] += scaleAmount;
                break;
            case GizmoAxis::Y:
                m_DeltaTransform[1] += scaleAmount;
                break;
            case GizmoAxis::Z:
                m_DeltaTransform[2] += scaleAmount;
                break;
            case GizmoAxis::XY:
                m_DeltaTransform[0] += scaleAmount;
                m_DeltaTransform[1] += scaleAmount;
                break;
            case GizmoAxis::XZ:
                m_DeltaTransform[0] += scaleAmount;
                m_DeltaTransform[2] += scaleAmount;
                break;
            case GizmoAxis::YZ:
                m_DeltaTransform[1] += scaleAmount;
                m_DeltaTransform[2] += scaleAmount;
                break;
            case GizmoAxis::XYZ:
                m_DeltaTransform[0] += scaleAmount;
                m_DeltaTransform[1] += scaleAmount;
                m_DeltaTransform[2] += scaleAmount;
                break;
            default:
                break;
            }
        }
        break;
        
    default:
        break;
    }
}

void Gizmo::EndDrag()
{
    m_IsDragging = false;
    m_SelectedAxis = GizmoAxis::None;
}
