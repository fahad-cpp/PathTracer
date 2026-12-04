#define NOMINMAX
#include "BVH.h"
#include "Timer.h"
#include "Utils.h"
#include <assert.h>
#include <iostream>
#include <random>

#define LAST_NODE_COUNT 1
constexpr float epsilon = std::numeric_limits<float>::epsilon();
void BVH::build(Scene &scene) {
    Timer timer;
    if (visualize) {
        uint32_t n = scene.spheres.size();
        for (const Model &model : scene.models) {
            n += model.indices.size();
        }
        visualizationAABB.reserve(2 * n - 1);
    }
    // build root node
    root = new BVHNode;
    nodesAllocated++;
    root->spheres.reserve(scene.spheres.size());
    for (const Sphere &sphere : scene.spheres) {
        root->spheres.push_back(sphere);
    }
    for (const Model &model : scene.models) {
        assert((model.indices.size() % 3) == 0 && "Invalid vertices");
        for (uint32_t i = 0; i < model.indices.size(); i += 3) {
            Triangle triangle = {
                .points = {
                    model.vertices[model.indices[i]].pos,
                    model.vertices[model.indices[i + 1]].pos,
                    model.vertices[model.indices[i + 2]].pos,
                },
                .normals = {
                    model.vertices[model.indices[i]].normal,
                    model.vertices[model.indices[i + 1]].normal,
                    model.vertices[model.indices[i + 2]].normal,
                },
                .material = {
                    .color = { 1.f, 1.f, 1.f },
                    .illumination = 0.f,
                    .metalness = 0.5f,
                },
            };
            root->triangles.push_back(triangle);
        }
    }
    updateAABB(root);
    subdivide(root, 0);
    timer.stop();
    std::cout << "Building BVH took " << timer.getTimeString() << "\n";
}
IntersectionData BVH::lookup(const Vector origin, const Vector direction, float min, float max, BVHNode *node) {
    static const IntersectionData noIntersection = {
        .point = {},
        .normal = {},
        .material = {},
        .intersection = FLT_MAX
    };

    if (!RayIntersectAABB(origin, direction, node->aabb)) {
        return noIntersection;
    }
    // leaf node
    if (node->left == nullptr && node->right == nullptr) {
        IntersectionData intersection = noIntersection;
        for (const Sphere &sphere : node->spheres) {
            IntersectionData raySphere = RayIntersectSphere(origin, direction, sphere);
            if (
                raySphere.intersection < intersection.intersection &&
                (raySphere.intersection >= min) &&
                (raySphere.intersection <= max)) {
                intersection = raySphere;
            }
        }
        for (const Triangle &triangle : node->triangles) {
            IntersectionData rayTriangle = RayIntersectTriangle(origin, direction, triangle);
            if (
                rayTriangle.intersection < intersection.intersection &&
                (rayTriangle.intersection >= min) &&
                (rayTriangle.intersection <= max)) {
                intersection = rayTriangle;
            }
        }
        if (visualize) {

            for (uint32_t i = 0; i < visualizationAABB.size(); ++i) {
                AABB visAABB = visualizationAABB[i];
                Colourf color = aabbColors[i];

                if (RayIntersectAABB(origin, direction, visAABB)) {
                    intersection = {
                        .point = {},
                        .normal = { 0, 0, -1 },
                        .material = {
                            .color = color,
                            .illumination = 0.f,
                            .metalness = 0.f },
                        .intersection = 0.1f
                    };
                }
            }
        }
        return intersection;
    }
    IntersectionData left = noIntersection;
    IntersectionData right = noIntersection;
    if (node->left != nullptr) {
        left = lookup(origin, direction, min, max, node->left);
    }
    if (node->right != nullptr) {
        right = lookup(origin, direction, min, max, node->right);
    }

    return (left.intersection < right.intersection) ? left : right;
}
void BVH::updateAABB(BVHNode *node) {
    Vector min = { FLT_MAX, FLT_MAX, FLT_MAX };
    Vector max = { -FLT_MAX, -FLT_MAX, -FLT_MAX };
    for (const Sphere &sphere : node->spheres) {
        Vector sphereMin = sphere.center - Vector{ sphere.radius, sphere.radius, sphere.radius };
        Vector sphereMax = sphere.center + Vector{ sphere.radius, sphere.radius, sphere.radius };
        if (sphereMin.x < min.x) {
            min.x = sphereMin.x;
        }
        if (sphereMin.y < min.y) {
            min.y = sphereMin.y;
        }
        if (sphereMin.z < min.z) {
            min.z = sphereMin.z;
        }

        if (sphereMax.x > max.x) {
            max.x = sphereMax.x;
        }
        if (sphereMax.y > max.y) {
            max.y = sphereMax.y;
        }
        if (sphereMax.z > max.z) {
            max.z = sphereMax.z;
        }
    }
    for (const Triangle &triangle : node->triangles) {
        for (uint32_t i = 0; i < 3; ++i) {
            const Vector point = triangle.points[i];
            if (point.x < min.x) {
                min.x = point.x;
            }
            if (point.y < min.y) {
                min.y = point.y;
            }
            if (point.z < min.z) {
                min.z = point.z;
            }

            if (point.x > max.x) {
                max.x = point.x;
            }
            if (point.y > max.y) {
                max.y = point.y;
            }
            if (point.z > max.z) {
                max.z = point.z;
            }
        }
    }
    node->aabb = { min, max };
    if (visualize) {
        static std::random_device device;
        static std::mt19937 gen(device());
        static std::uniform_real_distribution<float> unitDist(0.f, 1.f);
        visualizationAABB.push_back(node->aabb);
        aabbColors.push_back({ unitDist(gen), unitDist(gen), unitDist(gen) });
    }
}

void BVH::subdivide(BVHNode *node, uint32_t depth) {
    if (depth > MAX_DEPTH) {
        return;
    }
    assert(LAST_NODE_COUNT > 0);
    if ((node->spheres.size() + node->triangles.size()) <= LAST_NODE_COUNT) {
        minLeafElements = std::min(minLeafElements, static_cast<uint32_t>(node->spheres.size() + node->triangles.size()));
        maxLeafElements = std::max(maxLeafElements, static_cast<uint32_t>(node->spheres.size() + node->triangles.size()));
        return;
    }
    Vector dist = node->aabb.max - node->aabb.min;
    std::vector<Sphere> leftSpheres = {};
    std::vector<Triangle> leftTris = {};
    std::vector<Sphere> rightSpheres = {};
    std::vector<Triangle> rightTris = {};

    if ((dist.x > dist.y) && (dist.x > dist.z)) {
        // x is the longest axis
        float middle = node->aabb.min.x + (dist.x / 2.f);
        for (const Sphere &sphere : node->spheres) {
            if (sphere.center.x < middle) {
                leftSpheres.push_back(sphere);
            } else {
                rightSpheres.push_back(sphere);
            }
        }
        for (const Triangle &triangle : node->triangles) {
            if (centroid(triangle).x < middle) {
                leftTris.push_back(triangle);
            } else {
                rightTris.push_back(triangle);
            }
        }
    } else if (dist.y > dist.z) {
        // y is the longest axis
        float middle = node->aabb.min.y + (dist.y / 2.f);
        for (const Sphere &sphere : node->spheres) {
            if (sphere.center.y < middle) {
                leftSpheres.push_back(sphere);
            } else {
                rightSpheres.push_back(sphere);
            }
        }
        for (const Triangle &triangle : node->triangles) {
            if (centroid(triangle).y < middle) {
                leftTris.push_back(triangle);
            } else {
                rightTris.push_back(triangle);
            }
        }
    } else {
        // z is the longest axis
        float middle = node->aabb.min.z + (dist.z / 2.f);
        for (const Sphere &sphere : node->spheres) {
            if (sphere.center.z < middle) {
                leftSpheres.push_back(sphere);
            } else {
                rightSpheres.push_back(sphere);
            }
        }
        for (const Triangle &triangle : node->triangles) {
            if (centroid(triangle).z < middle) {
                leftTris.push_back(triangle);
            } else {
                rightTris.push_back(triangle);
            }
        }
    }
    //nothing changed , dont subdivide further
     if (
         (leftSpheres.size() + leftTris.size() == node->spheres.size() + node->triangles.size() ||
         (rightSpheres.size() + rightTris.size() == node->spheres.size() + node->triangles.size())) ) {
         minLeafElements = std::min(minLeafElements, static_cast<uint32_t>(node->spheres.size() + node->triangles.size()));
         maxLeafElements = std::max(maxLeafElements, static_cast<uint32_t>(node->spheres.size() + node->triangles.size()));
         return;
     }

    if (leftSpheres.size() || leftTris.size()) {
        BVHNode *left = new BVHNode;
        nodesAllocated++;
        left->left = nullptr;
        left->right = nullptr;
        left->spheres = leftSpheres;
        left->triangles = leftTris;
        updateAABB(left);
        node->left = left;
        subdivide(left, depth + 1);
    }
    if (rightSpheres.size() || rightTris.size()) {
        BVHNode *right = new BVHNode;
        nodesAllocated++;
        right->left = nullptr;
        right->right = nullptr;
        right->spheres = rightSpheres;
        right->triangles = rightTris;
        updateAABB(right);
        node->right = right;
        subdivide(right, depth + 1);
    }
}
void BVH::cleanup() {
    cleanupNode(root);
}
void BVH::cleanupNode(BVHNode *node) {
    if (node->left != nullptr) {
        cleanupNode(node->left);
        node->left = nullptr;
    }
    if (node->right != nullptr) {
        cleanupNode(node->right);
        node->right = nullptr;
    }
    delete node;
}

bool RayIntersectAABB(const Vector O, const Vector D, const AABB box) {
    const Vector ND = D / length(D);
    const float origin[3] = { O.x, O.y, O.z };
    const float direction[3] = { ND.x, ND.y, ND.z };
    const float bbMin[3] = { box.min.x, box.min.y, box.min.z };
    const float bbMax[3] = { box.max.x, box.max.y, box.max.z };

    float enterDist = 0.f;
    float exitDist = FLT_MAX;
    for (uint32_t i = 0; i < 3; ++i) {
        if (abs(direction[i]) <= epsilon) {
            if (origin[i] < bbMin[i] || origin[i] > bbMax[i]) {
                return false;
            } else {
                // Ray is inside the slab so skip this axis
                continue;
            }
        }
        float invDir = 1.f / direction[i];
        float nearT = (bbMin[i] - origin[i]) * invDir;
        float farT = (bbMax[i] - origin[i]) * invDir;
        if (nearT > farT) {
            std::swap(nearT, farT);
        }
        enterDist = std::max(enterDist, nearT);
        exitDist = std::min(exitDist, farT);

        if (enterDist > exitDist) {
            return false;
        }
    }
    return true;
}

IntersectionData RayIntersectSphere(const Vector origin, const Vector direction, const Sphere sphere) {
    // Ray Sphere intersection
    Vector CO = origin - sphere.center;
    float a = dot(direction, direction);
    float b = dot(CO, direction) * 2;
    float c = dot(CO, CO) - (sphere.radius * sphere.radius);

    float discriminant = (b * b) - (4 * a * c);
    float t = FLT_MAX;

    if (discriminant >= 0) {
        t = (-b - sqrt(discriminant)) / (2 * a);
    }
    Vector hitPoint = origin + (t * direction);
    IntersectionData intersection = {
        .point = hitPoint,
        .normal = normalize(hitPoint - sphere.center),
        .material = sphere.material,
        .intersection = t
    };
    return intersection;
}
IntersectionData RayIntersectTriangle(const Vector origin, const Vector direction, const Triangle &triangle) {
    IntersectionData intersection = {};
    float t = 0;
    Vector line1 = triangle.points[1] - triangle.points[0];
    Vector line2 = triangle.points[2] - triangle.points[1];
    Vector N = cross(line1, line2);
    float NdotRay = dot(N, direction);
    if (NdotRay > 0) {
        intersection.intersection = FLT_MAX;
        return intersection; // triangle is backfacing
    }
    float d = -dot(N, triangle.points[0]);
    t = -(dot(N, origin) + d) / NdotRay;
    if (t < 0) {
        intersection.intersection = FLT_MAX;
        return intersection;
    }

    Vector P = origin + (t * direction);

    Vector C;

    // edge 0
    Vector edge = triangle.points[1] - triangle.points[0];
    Vector pLine = P - triangle.points[0];
    C = cross(edge, pLine);

    if (dot(N, C) < 0) {
        intersection.intersection = FLT_MAX;
        return intersection; // Point is outside/Rightside edge 0;
    }

    // edge 1
    edge = triangle.points[2] - triangle.points[1];
    pLine = P - triangle.points[1];
    C = cross(edge, pLine);

    if (dot(N, C) < 0) {
        intersection.intersection = FLT_MAX;
        return intersection; // Point is outside/Rightside edge 1;
    }

    // edge 2
    edge = triangle.points[0] - triangle.points[2];
    pLine = P - triangle.points[2];
    C = cross(edge, pLine);

    if (dot(N, C) < 0) {
        intersection.intersection = FLT_MAX;
        return intersection; // Point is outside/Rightside edge 2;
    }
    intersection = {
        .point = P,
        .normal = N,
        .material = triangle.material,
        .intersection = t
    };
    return intersection;
}