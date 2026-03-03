#ifndef FILA_ASSET_HPP
#define FILA_ASSET_HPP

#include <gltfio/AssetLoader.h>
#include <gltfio/ResourceLoader.h>
#include <gltfio/MaterialProvider.h>
#include <objects/FilaObject.hpp>
// forward declarations (or include gltfio headers)
namespace filament::gltfio {
    class AssetLoader;
    class MaterialProvider;
    class ResourceLoader;
    class FilamentAsset;
}
class FilaAsset : public FilaObject {
public:
    FilaAsset(filament::Engine* engine) : FilaObject(engine) {}

    ~FilaAsset() override {
        if (mAssetLoader && mAvatarAsset) mAssetLoader->destroyAsset(mAvatarAsset);

        if (mMaterialProvider) {
            mMaterialProvider->destroyMaterials();
            delete mMaterialProvider;
        }
        if (mAssetLoader) filament::gltfio::AssetLoader::destroy(&mAssetLoader);

        if (mMaterialProvider) {               // ADD THIS
            delete mMaterialProvider;          //
            mMaterialProvider = nullptr;       //
        }

        // if (engine) {
        //     for (auto* mi : materialInstances) engine->destroy(mi);
        //     for (auto* t : textures) engine->destroy(t);
        // }

    }

    
    utils::Entity nativeRoot;

    filament::gltfio::FilamentAsset* mAvatarAsset = nullptr;
    filament::gltfio::MaterialProvider* mMaterialProvider = nullptr;
    filament::gltfio::AssetLoader* mAssetLoader = nullptr;
    utils::Entity getRoot() {
        if (mAvatarAsset) return mAvatarAsset->getRoot();
        return nativeRoot;
    }

    std::vector<filament::Texture*> textures;
    std::vector<filament::MaterialInstance*> materialInstances;
    // FBX path
    std::vector<utils::Entity> entities;              // all created entities (including mesh entities)
    std::vector<filament::VertexBuffer*> vbs;         // created VBs
    std::vector<filament::IndexBuffer*> ibs;          // created IBs


    // Keep alive while mAvatarAsset is alive:
    filament::gltfio::AssetLoader* gltfLoader = nullptr;
    filament::gltfio::MaterialProvider* gltfMatProvider = nullptr;
    filament::gltfio::ResourceLoader* gltfResLoader = nullptr;

    filament::gltfio::Animator* mAnimator = nullptr; 

};

#endif