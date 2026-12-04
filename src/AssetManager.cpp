#include "AssetManager.h"
#define STB_IMAGE_IMPLEMENTATION
#include "Timer.h"
#include <filesystem>
#include <fstream>
#include <unordered_set>
#include "Logging.h"
namespace AssetManager {
std::unordered_set<uint64_t> modelCache;
bool cacheInitialized = false;
std::hash<std::string> stringHasher;
std::vector<Model> models;

static void initCache() {
    if (!std::filesystem::exists("cache")) {
        return;
    }
    modelCache.clear();
    for (const auto &entry : std::filesystem::directory_iterator("cache")) {
        if (entry.path().extension() != ".fsmodel" && entry.path().extension() != ".fstex") {
            continue;
        }

        const std::string filename = entry.path().stem().string();
        uint64_t hash              = 0;
        std::from_chars(filename.c_str(), filename.c_str() + filename.length(), hash);
        if (entry.path().extension() == ".fsmodel") {
            modelCache.insert(hash);
        }
    }
}
static void cacheModel(const Model &model, uint64_t hash) {
    modelCache.insert(hash);
    std::filesystem::create_directory("cache");
    const std::string filepath = "cache/" + std::to_string(hash) + ".fsmodel";
    std::ofstream ofs(filepath, std::ios::binary);

    uint32_t vertexCount = static_cast<uint32_t>(model.vertices.size());
    uint32_t indexCount  = static_cast<uint32_t>(model.indices.size());
    ofs.write(reinterpret_cast<const char *>(&vertexCount), sizeof(uint32_t));
    ofs.write(reinterpret_cast<const char *>(&indexCount), sizeof(uint32_t));
    ofs.write(reinterpret_cast<const char *>(model.vertices.data()), static_cast<std::streamsize>(model.vertices.size() * sizeof(Vertex)));
    ofs.write(reinterpret_cast<const char *>(model.indices.data()), static_cast<std::streamsize>(model.indices.size() * sizeof(uint32_t)));

    ofs.close();
}
static ModelHandle loadCachedModel(uint64_t hash) {
    std::string filepath = "cache/" + std::to_string(hash) + ".fsmodel";
    std::ifstream ifs(filepath, std::ios::binary);
    uint32_t verticesCount = 0;
    uint32_t indicesCount  = 0;

    ifs.read(reinterpret_cast<char *>(&verticesCount), sizeof(uint32_t));
    ifs.read(reinterpret_cast<char *>(&indicesCount), sizeof(uint32_t));
    std::vector<Vertex> vertices(verticesCount);
    std::vector<uint32_t> indices(indicesCount);

    ifs.read(reinterpret_cast<char *>(vertices.data()), static_cast<std::streamsize>(verticesCount * sizeof(Vertex)));
    ifs.read(reinterpret_cast<char *>(indices.data()), static_cast<std::streamsize>(indicesCount * sizeof(uint32_t)));

    ifs.close();
    Model model = {
        vertices,
        indices
    };
    models.push_back(model);
    return static_cast<uint32_t>(models.size() - 1);
}
ModelHandle loadModel(const std::string &filepath, bool flipYZ) {
    Timer timer;
    timer.start();
    if (!cacheInitialized) {
        initCache();
        cacheInitialized = true;
    }

    uint64_t hash = stringHasher(filepath);
    if (modelCache.find(hash) != modelCache.end()) {
        ModelHandle model = loadCachedModel(hash);
        timer.stop();
        LOG_INFO("Loaded cached model " << hash << ".fsmodel" << " : (" << filepath << ") : " << timer.getTimeString());
        return model;
    }

    if(!std::filesystem::exists(filepath)){
        LOG_WARN("File " << filepath << " does not exist.");
        return INVALID_MODEL_HANDLE;
    }
    Model model = loadOBJ(filepath, flipYZ);
    cacheModel(model, hash);
    timer.stop();
    LOG_INFO("Loaded new model " << filepath << " : " << timer.getTimeString());
    models.push_back(model);
    return static_cast<uint32_t>(models.size() - 1);
}
Model getModel(ModelHandle handle) {
    if (handle == INVALID_MODEL_HANDLE) {
        LOG_WARN("Accessing Invalid Model");
        return Model{};
    }
    return models[handle];
}
const std::vector<Model> &getModels() {
    return models;
}
uint32_t getModelCount() {
    return static_cast<uint32_t>(models.size());
}
} // namespace AssetManager