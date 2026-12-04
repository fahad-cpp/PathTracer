#ifndef ASSETMANAGER_H
#define ASSETMANAGER_H
#include "Model.h"
namespace AssetManager {
ModelHandle loadModel(const std::string &filepath, bool flipYZ = false);
Model getModel(ModelHandle handle);
const std::vector<Model> &getModels();
uint32_t getModelCount();
} // namespace AssetManager
#endif