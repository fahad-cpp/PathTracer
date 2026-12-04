#ifndef MODEL_H
#define MODEL_H
#include "Utils.h"
#include <cstdint>
#include <string>
#include <vector>
struct Vertex {
    Vector pos;
    Vector normal;
};

struct OBJIndex {
    uint32_t position;
    uint32_t texture;
    uint32_t normal;
};
struct Model {
    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;
};
using ModelHandle = uint32_t;
constexpr uint32_t INVALID_MODEL_HANDLE = UINT32_MAX;
Model loadOBJ(const std::string &filepath, bool flipYZ = false);
#endif