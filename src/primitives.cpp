#include "primitives.h"
#include <windows.h>
#include <GL/gl.h>
#include <cmath>

void DrawCube()
{
    float s = 0.5f;

    glBegin(GL_QUADS);

    glNormal3f(0.0f, 0.0f, 1.0f);
    glTexCoord2f(0.0f, 0.0f); glVertex3f(-s, -s, s);
    glTexCoord2f(1.0f, 0.0f); glVertex3f(s, -s, s);
    glTexCoord2f(1.0f, 1.0f); glVertex3f(s, s, s);
    glTexCoord2f(0.0f, 1.0f); glVertex3f(-s, s, s);

    glNormal3f(0.0f, 0.0f, -1.0f);
    glTexCoord2f(1.0f, 0.0f); glVertex3f(-s, -s, -s);
    glTexCoord2f(1.0f, 1.0f); glVertex3f(-s, s, -s);
    glTexCoord2f(0.0f, 1.0f); glVertex3f(s, s, -s);
    glTexCoord2f(0.0f, 0.0f); glVertex3f(s, -s, -s);

    glNormal3f(0.0f, 1.0f, 0.0f);
    glTexCoord2f(0.0f, 1.0f); glVertex3f(-s, s, -s);
    glTexCoord2f(0.0f, 0.0f); glVertex3f(-s, s, s);
    glTexCoord2f(1.0f, 0.0f); glVertex3f(s, s, s);
    glTexCoord2f(1.0f, 1.0f); glVertex3f(s, s, -s);

    glNormal3f(0.0f, -1.0f, 0.0f);
    glTexCoord2f(0.0f, 0.0f); glVertex3f(-s, -s, -s);
    glTexCoord2f(1.0f, 0.0f); glVertex3f(s, -s, -s);
    glTexCoord2f(1.0f, 1.0f); glVertex3f(s, -s, s);
    glTexCoord2f(0.0f, 1.0f); glVertex3f(-s, -s, s);

    glNormal3f(-1.0f, 0.0f, 0.0f);
    glTexCoord2f(0.0f, 0.0f); glVertex3f(-s, -s, -s);
    glTexCoord2f(1.0f, 0.0f); glVertex3f(-s, -s, s);
    glTexCoord2f(1.0f, 1.0f); glVertex3f(-s, s, s);
    glTexCoord2f(0.0f, 1.0f); glVertex3f(-s, s, -s);

    glNormal3f(1.0f, 0.0f, 0.0f);
    glTexCoord2f(1.0f, 0.0f); glVertex3f(s, -s, -s);
    glTexCoord2f(1.0f, 1.0f); glVertex3f(s, s, -s);
    glTexCoord2f(0.0f, 1.0f); glVertex3f(s, s, s);
    glTexCoord2f(0.0f, 0.0f); glVertex3f(s, -s, s);

    glEnd();
}

void DrawSphere(int segments, int rings)
{
    float radius = 0.5f;

    for (int i = 0; i < rings; i++)
    {
        float theta1 = (float)i / rings * 3.14159f;
        float theta2 = (float)(i + 1) / rings * 3.14159f;

        glBegin(GL_QUAD_STRIP);

        for (int j = 0; j <= segments; j++)
        {
            float phi = (float)j / segments * 2.0f * 3.14159f;

            float x1 = sinf(theta1) * cosf(phi);
            float y1 = cosf(theta1);
            float z1 = sinf(theta1) * sinf(phi);

            float x2 = sinf(theta2) * cosf(phi);
            float y2 = cosf(theta2);
            float z2 = sinf(theta2) * sinf(phi);

            float u1 = (float)j / segments;
            float v1 = (float)i / rings;
            float u2 = (float)j / segments;
            float v2 = (float)(i + 1) / rings;

            glNormal3f(x1, y1, z1);
            glTexCoord2f(u1, v1);
            glVertex3f(x1 * radius, y1 * radius, z1 * radius);

            glNormal3f(x2, y2, z2);
            glTexCoord2f(u2, v2);
            glVertex3f(x2 * radius, y2 * radius, z2 * radius);
        }

        glEnd();
    }
}

void DrawPlane()
{
    float s = 1.0f;

    glBegin(GL_QUADS);
    glNormal3f(0.0f, 1.0f, 0.0f);

    glTexCoord2f(0.0f, 0.0f); glVertex3f(-s, 0.0f, -s);
    glTexCoord2f(1.0f, 0.0f); glVertex3f(s, 0.0f, -s);
    glTexCoord2f(1.0f, 1.0f); glVertex3f(s, 0.0f, s);
    glTexCoord2f(0.0f, 1.0f); glVertex3f(-s, 0.0f, s);

    glEnd();
}

void DrawCylinder(int segments)
{
    float radius = 0.3f;
    float height = 1.0f;
    float halfHeight = height / 2.0f;

    glBegin(GL_QUAD_STRIP);

    for (int i = 0; i <= segments; i++)
    {
        float angle = (float)i / segments * 2.0f * 3.14159f;
        float x = cosf(angle);
        float z = sinf(angle);
        float u = (float)i / segments;

        glNormal3f(x, 0.0f, z);
        glTexCoord2f(u, 0.0f); glVertex3f(x * radius, -halfHeight, z * radius);
        glTexCoord2f(u, 1.0f); glVertex3f(x * radius, halfHeight, z * radius);
    }

    glEnd();

    glBegin(GL_TRIANGLE_FAN);
    glNormal3f(0.0f, 1.0f, 0.0f);
    glTexCoord2f(0.5f, 0.5f); glVertex3f(0.0f, halfHeight, 0.0f);
    for (int i = 0; i <= segments; i++)
    {
        float angle = (float)i / segments * 2.0f * 3.14159f;
        float u = cosf(angle) * 0.5f + 0.5f;
        float v = sinf(angle) * 0.5f + 0.5f;
        glTexCoord2f(u, v); glVertex3f(cosf(angle) * radius, halfHeight, sinf(angle) * radius);
    }
    glEnd();

    glBegin(GL_TRIANGLE_FAN);
    glNormal3f(0.0f, -1.0f, 0.0f);
    glTexCoord2f(0.5f, 0.5f); glVertex3f(0.0f, -halfHeight, 0.0f);
    for (int i = segments; i >= 0; i--)
    {
        float angle = (float)i / segments * 2.0f * 3.14159f;
        float u = cosf(angle) * 0.5f + 0.5f;
        float v = sinf(angle) * 0.5f + 0.5f;
        glTexCoord2f(u, v); glVertex3f(cosf(angle) * radius, -halfHeight, sinf(angle) * radius);
    }
    glEnd();
}

void DrawCone(int segments)
{
    float radius = 0.5f;
    float height = 1.0f;
    float halfHeight = height / 2.0f;

    glBegin(GL_TRIANGLE_FAN);
    float ny = radius / height;
    float nyNorm = 1.0f / sqrtf(ny * ny + 1.0f);
    ny *= nyNorm;

    glTexCoord2f(0.5f, 1.0f); glVertex3f(0.0f, halfHeight, 0.0f);
    for (int i = 0; i <= segments; i++)
    {
        float angle = (float)i / segments * 2.0f * 3.14159f;
        float x = cosf(angle);
        float z = sinf(angle);
        float u = (float)i / segments;

        glNormal3f(x * nyNorm, ny, z * nyNorm);
        glTexCoord2f(u, 0.0f); glVertex3f(x * radius, -halfHeight, z * radius);
    }
    glEnd();

    glBegin(GL_TRIANGLE_FAN);
    glNormal3f(0.0f, -1.0f, 0.0f);
    glTexCoord2f(0.5f, 0.5f); glVertex3f(0.0f, -halfHeight, 0.0f);
    for (int i = segments; i >= 0; i--)
    {
        float angle = (float)i / segments * 2.0f * 3.14159f;
        float u = cosf(angle) * 0.5f + 0.5f;
        float v = sinf(angle) * 0.5f + 0.5f;
        glTexCoord2f(u, v); glVertex3f(cosf(angle) * radius, -halfHeight, sinf(angle) * radius);
    }
    glEnd();
}

void DrawPrimitive(int type)
{
    switch (type)
    {
    case PRIMITIVE_CUBE:
        DrawCube();
        break;
    case PRIMITIVE_SPHERE:
        DrawSphere();
        break;
    case PRIMITIVE_PLANE:
        DrawPlane();
        break;
    case PRIMITIVE_CYLINDER:
        DrawCylinder();
        break;
    case PRIMITIVE_CONE:
        DrawCone();
        break;
    }
}
