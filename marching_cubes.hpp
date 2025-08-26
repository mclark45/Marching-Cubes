#pragma once
#include <vector>

struct Vec3 {
    float x, y, z;
    Vec3();
    Vec3(float x, float y, float z);

    Vec3 operator+(const Vec3& other) const;
    Vec3 operator-(const Vec3& other) const;
    Vec3 operator*(float t) const;
};

struct Triangle {
    Vec3 p0, p1, p2;
    Vec3 normal;  // face normal
};

// Scalar field is expected to be 3D array: scalarField[x][y][z]
std::vector<Triangle> generateMesh(float scalarField[32][32][32], float isoLevel);

// Utility to calculate normal for a triangle
Vec3 calculateNormal(const Triangle& tri);
