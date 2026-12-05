#ifndef SCENE_H
#define SCENE_H
#include <FSWindow.h>
#include "Model.h"
#include <vector>
#include "Utils.h"
struct Material {
    Colourf color;
    float illumination;
    float metalness;
};

struct Sphere {
    Vector center;
    float radius;
    Material material;
};
struct Triangle{
    Vector points[3];
    Vector normals[3];
    Material material;
};

static inline Vector centroid(const Triangle& triangle){
    Vector result;
    result.x = (triangle.points[0].x + triangle.points[1].x + triangle.points[2].x) / 3.f;
    result.y = (triangle.points[0].y + triangle.points[1].y + triangle.points[2].y) / 3.f;
    result.z = (triangle.points[0].z + triangle.points[1].z + triangle.points[2].z) / 3.f;
    return result;
}
// get single normal for the triangle
static inline Vector getNormal(const Triangle& triangle){
    const Vector line1 = triangle.points[1] - triangle.points[0];
    const Vector line2 = triangle.points[2] - triangle.points[1];
    return cross(line1, line2);
}
struct Scene {
    Vector cameraPos = {};
    Vector cameraRotation = {};
    std::vector<Sphere> spheres;
    std::vector<Model> models;
};

struct IntersectionData {
    Vector point;
    Vector normal;
    Material material;
    float intersection;
};
#endif