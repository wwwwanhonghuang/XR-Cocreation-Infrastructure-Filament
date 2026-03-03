#include <context/RuntimeContextManager.hpp>


filament::Material* getMaterial(RuntimeContext* runtime, const std::string& id) {
    auto it = runtime->mMaterials.find(id);
    return (it == runtime->mMaterials.end()) ? nullptr : it->second.get();
}
