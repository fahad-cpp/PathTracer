#ifndef BVH_H
#define BVH_H
#include "Scene.h"
constexpr uint32_t MAX_DEPTH=18; 
struct AABB {
    Vector min, max;
};
struct BVHNode {
    BVHNode *left = nullptr;
    BVHNode *right = nullptr;
    AABB aabb;
    std::vector<Sphere> spheres;
    std::vector<Triangle> triangles;
};
class BVH {
  // stats
  uint32_t nodesAllocated=0;
  uint32_t maxLeafElements=0;
  uint32_t minLeafElements=UINT32_MAX;
  public:
    bool visualize = false;
    std::vector<AABB> visualizationAABB;
    std::vector<Colourf> aabbColors;
    BVHNode *root = nullptr;
    void build(Scene &scene);
    IntersectionData lookup(const Vector origin, const Vector direction, float min, float max, BVHNode *node);
    void cleanup();

  private:
    void updateAABB(BVHNode *node);
    void subdivide(BVHNode *node,uint32_t depth);
    void cleanupNode(BVHNode *node);
};

bool RayIntersectAABB(const Vector origin, const Vector direction, const AABB box);
IntersectionData RayIntersectSphere(const Vector origin, const Vector direction, const Sphere sphere);
IntersectionData RayIntersectTriangle(const Vector origin, const Vector direction, const Triangle &triangle);
#endif