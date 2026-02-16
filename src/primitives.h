#pragma once

void DrawCube();
void DrawSphere(int segments = 16, int rings = 16);
void DrawPlane();
void DrawCylinder(int segments = 16);
void DrawCone(int segments = 16);

enum PrimitiveType
{
    PRIMITIVE_CUBE,
    PRIMITIVE_SPHERE,
    PRIMITIVE_PLANE,
    PRIMITIVE_CYLINDER,
    PRIMITIVE_CONE,
    PRIMITIVE_COUNT
};

void DrawPrimitive(int type);
