#ifndef GLB_ASSET_LOADER_HPP
#define GLB_ASSET_LOADER_HPP
#include <utils/EntityManager.h>
#include <objects/FilaAsset.hpp>
#include <memory>

std::shared_ptr<FilaAsset> setup_glb_asset(const std::string& path, std::shared_ptr<RuntimeContext> ctx, filament::Engine* engine) {
    printf("=== Starting setupAvatar ===\n");
    printf("Path: %s\n", path.c_str());

    
    // Initialize Name Manager
    if (!ctx->mNameManager) {
        printf("Creating NameManager...\n");
        ctx->mNameManager = new utils::NameComponentManager(utils::EntityManager::get());
        printf("NameManager created\n");
    }

    std::shared_ptr<FilaAsset> asset = std::make_unique<FilaAsset>(engine);

    asset->mMaterialProvider = filament::gltfio::createUbershaderProvider(
        engine,
        UBERARCHIVE_DEFAULT_DATA,
        UBERARCHIVE_DEFAULT_SIZE
    );
    if (!asset->mMaterialProvider) {
        printf("ERROR: Failed to create material provider\n");
        return nullptr;
    }

    // 2. Configure asset loader with the provider
    filament::gltfio::AssetConfiguration config;
    config.engine = engine;
    config.materials = asset->mMaterialProvider; // Now valid
    config.names = ctx->mNameManager;
    

    
    // Create asset loader
    printf("Creating AssetLoader...\n");
    asset->mAssetLoader = filament::gltfio::AssetLoader::create(config);
    if (!asset->mAssetLoader) {
        printf("ERROR: Failed to create AssetLoader\n");
        return nullptr;
    }
    printf("AssetLoader created successfully\n");

    // Read file
    printf("Opening file: %s\n", path.c_str());
    std::ifstream is(path, std::ios::binary | std::ios::ate);
    if (!is.is_open()) {
        printf("ERROR: Could not open file at %s\n", path.c_str());
        return nullptr;
    }

    std::streamsize size = is.tellg();
    printf("File size: %ld bytes\n", size);
    
    is.seekg(0, std::ios::beg);
    std::vector<uint8_t> buffer(size);
    
    printf("Reading file...\n");
    if (!is.read((char*)buffer.data(), size)) {
        printf("ERROR: Failed to read file\n");
        return nullptr;
    }
    printf("File read successfully\n");

    // Create asset
    printf("Creating asset from buffer...\n");
    auto* mAvatarAsset = asset->mAssetLoader->createAsset(buffer.data(), (uint32_t)buffer.size());
    
    if (!mAvatarAsset) {
        printf("ERROR: Failed to create asset from buffer\n");
        return nullptr;
    }

    printf("Asset created successfully\n");
    printf("Entity count: %zu\n", mAvatarAsset->getEntityCount());

    // Create resource loader
    printf("Creating ResourceLoader...\n");
    filament::gltfio::ResourceConfiguration resourceConfig = {};
    resourceConfig.engine = engine;
    resourceConfig.normalizeSkinningWeights = true;
    
    filament::gltfio::ResourceLoader resourceLoader(resourceConfig);
    resourceLoader.addTextureProvider("image/png",
        filament::gltfio::createStbProvider(engine));
    resourceLoader.addTextureProvider("image/jpeg",
        filament::gltfio::createStbProvider(engine));

    // Load resources
    printf("Loading resources...\n");
    if (!resourceLoader.loadResources(mAvatarAsset)) {
        printf("ERROR: Failed to load resources\n");
        return nullptr;
    }
    printf("Resources loaded successfully\n");

    asset->mAvatarAsset = mAvatarAsset;
    return asset;


}
#endif