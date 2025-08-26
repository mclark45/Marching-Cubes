#include "marching_cubes.hpp"
#include "marching_tables.hpp" // edgeTable and triTable
#include <cmath>

Vec3::Vec3() : x(0), y(0), z(0) {}
Vec3::Vec3(float x, float y, float z) : x(x), y(y), z(z) {}
Vec3 Vec3::operator+(const Vec3& other) const {
    return Vec3(x + other.x, y + other.y, z + other.z);
}
Vec3 Vec3::operator-(const Vec3& other) const {
    return Vec3(x - other.x, y - other.y, z - other.z);
}
Vec3 Vec3::operator*(float t) const {
    return Vec3(x * t, y * t, z * t);
}

static Vec3 interpolateVertex(const Vec3& p1, const Vec3& p2, float valp1, float valp2, float isoLevel) {
    if (fabs(isoLevel - valp1) < 0.00001f) return p1;
    if (fabs(isoLevel - valp2) < 0.00001f) return p2;
    if (fabs(valp1 - valp2) < 0.00001f) return p1;
    float t = (isoLevel - valp1) / (valp2 - valp1);
    return p1 + (p2 - p1) * t;
}

// use cross product to calculate surface normal
Vec3 calculateNormal(const Triangle& tri) {
    Vec3 u = tri.p1 - tri.p0;
    Vec3 v = tri.p2 - tri.p0;
    Vec3 n(
        u.y * v.z - u.z * v.y,
        u.z * v.x - u.x * v.z,
        u.x * v.y - u.y * v.x
    );
    // normalize
    float length = sqrt(n.x * n.x + n.y * n.y + n.z * n.z);
    if (length > 0.00001f) {
        n.x /= length;
        n.y /= length;
        n.z /= length;
    }
    return n;
}


std::vector<Triangle> generateMesh(float scalarField[32][32][32], float isoLevel) {
    std::vector<Triangle> triangles;

    for (int x = 0; x < 31; ++x) {
        for (int y = 0; y < 31; ++y) {
            for (int z = 0; z < 31; ++z) {
                Vec3 pos[8] = {
                    Vec3(x, y, z),
                    Vec3(x + 1, y, z),
                    Vec3(x + 1, y + 1, z),
                    Vec3(x, y + 1, z),
                    Vec3(x, y, z + 1),
                    Vec3(x + 1, y, z + 1),
                    Vec3(x + 1, y + 1, z + 1),
                    Vec3(x, y + 1, z + 1)
                };

                float val[8] = {
                    scalarField[x][y][z],
                    scalarField[x + 1][y][z],
                    scalarField[x + 1][y + 1][z],
                    scalarField[x][y + 1][z],
                    scalarField[x][y][z + 1],
                    scalarField[x + 1][y][z + 1],
                    scalarField[x + 1][y + 1][z + 1],
                    scalarField[x][y + 1][z + 1]
                };

                int cubeIndex = 0;
                for (int i = 0; i < 8; ++i)
                    if (val[i] < isoLevel)
                        cubeIndex |= (1 << i);

                if (edgeTable[cubeIndex] == 0)
                    continue;

                Vec3 vertList[12];
                if (edgeTable[cubeIndex] & 1)
                    vertList[0] = interpolateVertex(pos[0], pos[1], val[0], val[1], isoLevel);
                if (edgeTable[cubeIndex] & 2)
                    vertList[1] = interpolateVertex(pos[1], pos[2], val[1], val[2], isoLevel);
                if (edgeTable[cubeIndex] & 4)
                    vertList[2] = interpolateVertex(pos[2], pos[3], val[2], val[3], isoLevel);
                if (edgeTable[cubeIndex] & 8)
                    vertList[3] = interpolateVertex(pos[3], pos[0], val[3], val[0], isoLevel);
                if (edgeTable[cubeIndex] & 16)
                    vertList[4] = interpolateVertex(pos[4], pos[5], val[4], val[5], isoLevel);
                if (edgeTable[cubeIndex] & 32)
                    vertList[5] = interpolateVertex(pos[5], pos[6], val[5], val[6], isoLevel);
                if (edgeTable[cubeIndex] & 64)
                    vertList[6] = interpolateVertex(pos[6], pos[7], val[6], val[7], isoLevel);
                if (edgeTable[cubeIndex] & 128)
                    vertList[7] = interpolateVertex(pos[7], pos[4], val[7], val[4], isoLevel);
                if (edgeTable[cubeIndex] & 256)
                    vertList[8] = interpolateVertex(pos[0], pos[4], val[0], val[4], isoLevel);
                if (edgeTable[cubeIndex] & 512)
                    vertList[9] = interpolateVertex(pos[1], pos[5], val[1], val[5], isoLevel);
                if (edgeTable[cubeIndex] & 1024)
                    vertList[10] = interpolateVertex(pos[2], pos[6], val[2], val[6], isoLevel);
                if (edgeTable[cubeIndex] & 2048)
                    vertList[11] = interpolateVertex(pos[3], pos[7], val[3], val[7], isoLevel);

                for (int i = 0; triTable[cubeIndex][i] != -1; i += 3) {
                    Triangle tri;
                    tri.p0 = vertList[triTable[cubeIndex][i]];
                    tri.p1 = vertList[triTable[cubeIndex][i + 1]];
                    tri.p2 = vertList[triTable[cubeIndex][i + 2]];
                    tri.normal = calculateNormal(tri);
                    triangles.push_back(tri);
                }
            }
        }
    }

    return triangles;
}
