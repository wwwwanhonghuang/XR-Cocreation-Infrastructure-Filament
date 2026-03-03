#ifndef VRM_ASSET_LOADER_HPP
#define VRM_ASSET_LOADER_HPP


#include <gltfio/MaterialProvider.h>
#include <gltfio/AssetLoader.h>
#include <gltfio/ResourceLoader.h>
#include <gltfio/materials/uberarchive.h>

// ----- ubershader archive symbol compatibility -----
#ifndef UBERARCHIVE
    #ifdef UBERARCHIVE_DEFAULT_DATA
        #define UBERARCHIVE UBERARCHIVE_DEFAULT_DATA
    #endif
#endif

#ifndef UBERARCHIVE_SIZE
    #ifdef UBERARCHIVE_DEFAULT_SIZE
        #define UBERARCHIVE_SIZE UBERARCHIVE_DEFAULT_SIZE
    #endif
#endif

#ifndef UBERARCHIVE
    #error "UBERARCHIVE symbol not found. Check gltfio/materials/uberarchive.h for the actual symbol names."
#endif
#ifndef UBERARCHIVE_SIZE
    #error "UBERARCHIVE_SIZE symbol not found. Check gltfio/materials/uberarchive.h for the actual symbol names."
#endif
#include <memory>
#include <string>
#include <vector>
#include <fstream>
#include <cstdio>
#include <cstdint>

// Filament
#include <filament/Engine.h>
#include <filament/Scene.h>
#include <gltfio/Animator.h>
// Utils
#include <utils/EntityManager.h>
#include <utils/NameComponentManager.h>
#include <gltfio/TextureProvider.h>
// gltfio (Filament)
#include <gltfio/AssetLoader.h>
#include <gltfio/FilamentAsset.h>
#include <gltfio/ResourceLoader.h>
#include <gltfio/MaterialProvider.h>
#include <gltfio/materials/uberarchive.h>

// Project
#include <objects/FilaAsset.hpp>
#include <context/RuntimeContext.hpp>
using namespace filament;
using namespace filament::math;
using namespace utils;
// -------------------- helpers --------------------

static bool readBinaryFile(const std::string& path, std::vector<uint8_t>& out) {
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file.is_open()) return false;
    std::streamsize size = file.tellg();
    if (size <= 0) return false;
    file.seekg(0, std::ios::beg);
    out.resize((size_t)size);
    return (bool)file.read((char*)out.data(), size);
}

// -------------------- REQUIRED: add these to FilaAsset --------------------
/*
In your objects/FilaAsset.hpp add fields like:

#include <gltfio/AssetLoader.h>
#include <gltfio/MaterialProvider.h>
#include <gltfio/ResourceLoader.h>
#include <gltfio/FilamentAsset.h>

struct FilaAsset {
    ...
    gltfio::FilamentAsset* mAvatarAsset = nullptr;

    // Keep these alive as long as mAvatarAsset is alive
    gltfio::AssetLoader*   gltfLoader = nullptr;
    gltfio::MaterialProvider* gltfMatProvider = nullptr;
    gltfio::ResourceLoader*   gltfResLoader = nullptr;
    ...
};

*/

// -------------------- main entry --------------------
using namespace filament::gltfio;
inline std::shared_ptr<FilaAsset> setup_vrm_asset(
    const std::string& path,
    RuntimeContext* ctx,
    filament::Engine* engine,
    filament::Scene* scene
) {
    using namespace filament;
    using namespace utils;
    using namespace gltfio;

    

    printf("=== Starting VRM Loader (gltfio, Filament v1.69.2) ===\n");
    printf("Path: %s\n", path.c_str());

    if (!engine || !scene || !ctx) {
        printf("ERROR: engine/scene/ctx null\n");
        return nullptr;
    }

    // VRM is GLB, load as binary glTF.
    std::vector<uint8_t> bytes;
    if (!readBinaryFile(path, bytes)) {
        printf("ERROR: Failed to read file: %s\n", path.c_str());
        return nullptr;
    }

    // Ensure NameComponentManager exists (needed by AssetConfiguration in v1.69.2)
    if (!ctx->mNameManager) {
        ctx->mNameManager = new NameComponentManager(EntityManager::get());
    }

    // 1) MaterialProvider (ubershader)
    MaterialProvider* matProvider = createUbershaderProvider(engine, UBERARCHIVE, UBERARCHIVE_SIZE);
    if (!matProvider) {
        printf("ERROR: createUbershaderProvider failed\n");
        return nullptr;
    }

    // 2) AssetLoader
    filament::gltfio::AssetConfiguration config = {
        engine,
        matProvider,
        ctx->mNameManager,
        &utils::EntityManager::get()
    };
    AssetLoader* loader = AssetLoader::create(config);
    if (!loader) {
        printf("ERROR: AssetLoader::create failed\n");
        matProvider->destroyMaterials();
        delete matProvider;
        return nullptr;
    }

    // 3) Create FilamentAsset from GLB bytes
    FilamentAsset* glbAsset = loader->createAsset(bytes.data(), bytes.size());
    if (!glbAsset) {
        printf("ERROR: loader->createAsset failed (not valid GLB?)\n");
        AssetLoader::destroy(&loader);
        matProvider->destroyMaterials();
        delete matProvider;
        return nullptr;
    }

    // 4) ResourceLoader setup
    gltfio::ResourceConfiguration resConfig = {};
    resConfig.engine = engine;
    resConfig.normalizeSkinningWeights = true; 

    // Create loader
    ResourceLoader* resLoader = new ResourceLoader(resConfig);

    // Create decoders
    auto stbProvider = gltfio::createStbProvider(engine);
    if (stbProvider) {
        printf("DEBUG: StbProvider created successfully.\n");
    } else {
        printf("DEBUG: ERROR - StbProvider is NULL. Check your linking!\n");
    }
    // Standard matches
    resLoader->addTextureProvider("image/png", stbProvider);
    resLoader->addTextureProvider("image/jpeg", stbProvider);
    
    // Escaped matches (exactly what your log is printing)
    resLoader->addTextureProvider("image\\/png", stbProvider);
    resLoader->addTextureProvider("image\\/jpeg", stbProvider);
    resLoader->addTextureProvider("image\\/jpg", stbProvider);

    // CRITICAL: Ensure the asset is in a clean state before loading
    // and that no other thread is touching it.
    bool success = resLoader->loadResources(glbAsset);
    
    if (!success) {
        printf("ERROR: ResourceLoader failed for some reason.\n");
    }

    // This is vital for Vulkan to sync the buffer uploads
    engine->flushAndWait();

    // Clean up the decoder (the textures are now GPU handles)
    delete stbProvider;

    // Finally release the raw GLB bytes
    glbAsset->releaseSourceData();


    // 5) Wrap into your project asset container
    auto out = std::make_shared<FilaAsset>(engine);
    out->mAvatarAsset = glbAsset;
    out->nativeRoot   = glbAsset->getRoot();
    out->mAnimator = glbAsset->getInstance()->getAnimator();    
    // IMPORTANT: Keep these alive, DO NOT destroy now.
    out->gltfLoader      = loader;
    out->gltfMatProvider = matProvider;
    out->gltfResLoader   = resLoader;

    // Collect entities but DO NOT add to scene
    const utils::Entity* ents = glbAsset->getEntities();
    const size_t n = glbAsset->getEntityCount();
    for (size_t i = 0; i < n; i++) {
        out->entities.push_back(ents[i]);
    }

    printf("VRM/GLB loaded: %zu entities\n", n);

    // 7) Optional: build name → entity map
    // NameComponentManager can be used to query names if present.
    // NOTE: this depends on your integration; some assets may not have names for all nodes.
    ctx->fbxNodes.clear();
    for (size_t i = 0; i < n; i++) {
        auto inst = ctx->mNameManager->getInstance(ents[i]);
        if (inst) {
            const char* nm = ctx->mNameManager->getName(inst);
            if (nm && nm[0]) {
                ctx->fbxNodes[nm] = ents[i]; // reuse map; or create ctx->vrmNodes
            }
        }
    }

    printf("=== VRM Loader Finished ===\n");
    return out;
}

// -------------------- cleanup (call this on shutdown / asset unload) --------------------
// Call before destroying Engine.
// Also remove entities from Scene before destroying the FilamentAsset.

inline void destroy_vrm_asset(
    std::shared_ptr<FilaAsset> asset,
    filament::Engine* engine,
    filament::Scene* scene
) {

    if (!asset) return;

    // 1) Remove from scene
    if (scene) {
        for (auto e : asset->entities) {
            scene->remove(e);
        }
    }

    // 2) Destroy FilamentAsset via loader (important)
    if (asset->gltfLoader && asset->mAvatarAsset) {
        asset->gltfLoader->destroyAsset(asset->mAvatarAsset);
        asset->mAvatarAsset = nullptr;
    }

    // 3) Destroy ResourceLoader
    if (asset->gltfResLoader) {
        delete asset->gltfResLoader;
        asset->gltfResLoader = nullptr;
    }

    // 4) Destroy AssetLoader
    if (asset->gltfLoader) {
        AssetLoader::destroy(&asset->gltfLoader);
        asset->gltfLoader = nullptr;
    }

    // 5) Destroy MaterialProvider materials last
    if (asset->gltfMatProvider) {
        asset->gltfMatProvider->destroyMaterials();
        delete asset->gltfMatProvider;
        asset->gltfMatProvider = nullptr;
    }

    asset->entities.clear();
    asset->nativeRoot = utils::Entity{};
    
}

#endif // VRM_ASSET_LOADER_HPP