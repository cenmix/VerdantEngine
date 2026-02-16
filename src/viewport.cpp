#include "viewport.h"
#include "gl_loader.h"
#include "primitives.h"
#include "texture.h"
#include <cmath>
#include <iostream>

void Viewport::Init()
{
    Resize(m_Width, m_Height);
}

void Viewport::Cleanup()
{
    if (m_Texture)
    {
        glDeleteTextures(1, &m_Texture);
        m_Texture = 0;
    }
    if (m_DepthBuffer)
    {
        GL::glDeleteRenderbuffers(1, &m_DepthBuffer);
        m_DepthBuffer = 0;
    }
    if (m_FBO)
    {
        GL::glDeleteFramebuffers(1, &m_FBO);
        m_FBO = 0;
    }
}

void Viewport::Resize(int width, int height)
{
    if (width <= 0 || height <= 0) return;

    Cleanup();

    m_Width = width;
    m_Height = height;

    GL::glGenFramebuffers(1, &m_FBO);
    GL::glBindFramebuffer(GL_FRAMEBUFFER, m_FBO);

    glGenTextures(1, &m_Texture);
    glBindTexture(GL_TEXTURE_2D, m_Texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    GL::glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_Texture, 0);

    GL::glGenRenderbuffers(1, &m_DepthBuffer);
    GL::glBindRenderbuffer(GL_RENDERBUFFER, m_DepthBuffer);
    GL::glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, width, height);
    GL::glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, m_DepthBuffer);

    GL::glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void Viewport::SetupProjection()
{
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    float aspect = (float)m_Width / (float)m_Height;
    float fov = 45.0f;
    float near_plane = 0.1f;
    float far_plane = 100.0f;
    float f = 1.0f / tanf(fov * 3.14159f / 360.0f);
    float projection[16] = {0};
    projection[0] = f / aspect;
    projection[5] = f;
    projection[10] = (far_plane + near_plane) / (near_plane - far_plane);
    projection[11] = -1.0f;
    projection[14] = (2.0f * far_plane * near_plane) / (near_plane - far_plane);
    glLoadMatrixf(projection);
}

void Viewport::SetupCamera(float distance, float rotX, float rotY, float targetX, float targetY, float targetZ)
{
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glTranslatef(0.0f, 0.0f, -distance);
    glRotatef(rotX, 1.0f, 0.0f, 0.0f);
    glRotatef(rotY, 0.0f, 1.0f, 0.0f);
    glTranslatef(-targetX, -targetY, -targetZ);
}

void Viewport::SetupLighting()
{
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);

    float ambient[] = { 0.2f, 0.2f, 0.2f, 1.0f };
    float diffuse[] = { 0.8f, 0.8f, 0.8f, 1.0f };
    float specular[] = { 1.0f, 1.0f, 1.0f, 1.0f };
    float position[] = { 5.0f, 5.0f, 5.0f, 1.0f };

    glLightfv(GL_LIGHT0, GL_AMBIENT, ambient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, diffuse);
    glLightfv(GL_LIGHT0, GL_SPECULAR, specular);
    glLightfv(GL_LIGHT0, GL_POSITION, position);

    float matAmbient[] = { 0.1f, 0.1f, 0.1f, 1.0f };
    float matDiffuse[] = { 0.8f, 0.8f, 0.8f, 1.0f };
    float matSpecular[] = { 0.5f, 0.5f, 0.5f, 1.0f };
    float matShininess[] = { 32.0f };

    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, matAmbient);
    glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, matDiffuse);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, matSpecular);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SHININESS, matShininess);

    glEnable(GL_NORMALIZE);
}

void Viewport::DrawMesh(const MeshData& mesh)
{
    glPushMatrix();

    glTranslatef(mesh.transform.position[0], mesh.transform.position[1], mesh.transform.position[2]);
    glRotatef(mesh.transform.rotation[0], 1.0f, 0.0f, 0.0f);
    glRotatef(mesh.transform.rotation[1], 0.0f, 1.0f, 0.0f);
    glRotatef(mesh.transform.rotation[2], 0.0f, 0.0f, 1.0f);
    glScalef(mesh.transform.scale[0], mesh.transform.scale[1], mesh.transform.scale[2]);

    glColor3f(mesh.material.color[0], mesh.material.color[1], mesh.material.color[2]);
    
    GLuint textureId = 0;
    bool hasTexture = false;
    if (!mesh.material.diffuseTexture.empty())
    {
        textureId = TextureManager::GetInstance().LoadTexture(mesh.material.diffuseTexture);
        if (textureId == 0)
        {
            textureId = TextureManager::GetInstance().CreateCheckerTexture();
        }
        if (textureId != 0)
        {
            hasTexture = true;
            glEnable(GL_TEXTURE_2D);
            glBindTexture(GL_TEXTURE_2D, textureId);
            glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
        }
    }

    if (mesh.type == "Cube" || mesh.type == "cube")
    {
        DrawCube();
    }
    else if (mesh.type == "Sphere" || mesh.type == "sphere")
    {
        DrawSphere();
    }
    else if (mesh.type == "Plane" || mesh.type == "plane")
    {
        DrawPlane();
    }
    else if (mesh.type == "Cylinder" || mesh.type == "cylinder")
    {
        DrawCylinder();
    }
    else if (mesh.type == "Cone" || mesh.type == "cone")
    {
        DrawCone();
    }
    
    if (hasTexture)
    {
        glDisable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, 0);
    }

    glPopMatrix();
}

void Viewport::Render(int primitiveType, float cameraDistance, float cameraRotX, float cameraRotY)
{
    GL::glBindFramebuffer(GL_FRAMEBUFFER, m_FBO);
    glViewport(0, 0, m_Width, m_Height);

    glClearColor(0.1f, 0.1f, 0.12f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glEnable(GL_DEPTH_TEST);
    SetupLighting();

    SetupProjection();
    SetupCamera(cameraDistance, cameraRotX, cameraRotY);

    glColor3f(1.0f, 1.0f, 1.0f);
    DrawPrimitive(primitiveType);

    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);

    GL::glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void Viewport::RenderModel(const ModelData& model, float cameraDistance, float cameraRotX, float cameraRotY, float targetX, float targetY, float targetZ)
{
    GL::glBindFramebuffer(GL_FRAMEBUFFER, m_FBO);
    glViewport(0, 0, m_Width, m_Height);

    glClearColor(0.1f, 0.1f, 0.12f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glEnable(GL_DEPTH_TEST);
    SetupLighting();

    SetupProjection();
    SetupCamera(cameraDistance, cameraRotX, cameraRotY, targetX, targetY, targetZ);

    for (const auto& mesh : model.meshes)
    {
        if (mesh.type != "Camera")
        {
            DrawMesh(mesh);
        }
    }

    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);

    GL::glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void Viewport::RenderModelWithGrid(const ModelData& model, float cameraDistance, float cameraRotX, float cameraRotY, float targetX, float targetY, float targetZ, bool showGrid)
{
    GL::glBindFramebuffer(GL_FRAMEBUFFER, m_FBO);
    glViewport(0, 0, m_Width, m_Height);

    glClearColor(0.1f, 0.1f, 0.12f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glEnable(GL_DEPTH_TEST);
    SetupLighting();

    SetupProjection();
    SetupCamera(cameraDistance, cameraRotX, cameraRotY, targetX, targetY, targetZ);

    if (showGrid)
    {
        DrawGrid();
    }

    for (const auto& mesh : model.meshes)
    {
        if (mesh.type != "Camera")
        {
            DrawMesh(mesh);
        }
    }

    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);

    GL::glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void Viewport::RenderModelWithGridAndGizmo(const ModelData& model, Gizmo& gizmo, float cameraDistance, float cameraRotX, float cameraRotY, float targetX, float targetY, float targetZ, bool showGrid)
{
    GL::glBindFramebuffer(GL_FRAMEBUFFER, m_FBO);
    glViewport(0, 0, m_Width, m_Height);

    glClearColor(0.1f, 0.1f, 0.12f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glEnable(GL_DEPTH_TEST);
    SetupLighting();

    SetupProjection();
    SetupCamera(cameraDistance, cameraRotX, cameraRotY, targetX, targetY, targetZ);

    if (showGrid)
    {
        DrawGrid();
    }

    for (const auto& mesh : model.meshes)
    {
        if (mesh.type != "Camera")
        {
            DrawMesh(mesh);
        }
    }

    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    
    gizmo.Render();
    
    glEnable(GL_LIGHTING);
    glEnable(GL_DEPTH_TEST);

    GL::glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void Viewport::RenderGizmo(Gizmo& gizmo, float cameraDistance, float cameraRotX, float cameraRotY, float targetX, float targetY, float targetZ)
{
    GL::glBindFramebuffer(GL_FRAMEBUFFER, m_FBO);
    
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);
    
    SetupProjection();
    SetupCamera(cameraDistance, cameraRotX, cameraRotY, targetX, targetY, targetZ);
    
    gizmo.Render();
    
    glEnable(GL_LIGHTING);
    glEnable(GL_DEPTH_TEST);
    
    GL::glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void Viewport::DrawGrid()
{
    glDisable(GL_LIGHTING);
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
