#include "App.hpp"
#include <filament/VertexBuffer.h>
#include <filament/IndexBuffer.h>
#include <filament/RenderableManager.h>
#include <filament/TransformManager.h>
#include <filament/LightManager.h>
#include <filament/Material.h>
#include <filament/Viewport.h>
#include <utils/EntityManager.h>
#include <math/norm.h>
#include <fstream>
#include <vector>
#include <utils/NameComponentManager.h>

#include <utils/asset_loader/glb_asset_loader.hpp>
#include <utils/asset_loader/fbx_asset_loader.hpp>
#include <motion_capture/op_kp_avatar_mapping.hpp>
#include <openpose/headers.hpp>
#include <memory>
#include <string>


using namespace filament;
using namespace filament::math;
using namespace utils;



static void addAssetToScene(filament::Scene* scene, FilaAsset* asset) {
    if (!scene || !asset) return;

    if (asset->mAvatarAsset) {
        const utils::Entity* ents = asset->mAvatarAsset->getEntities();
        const size_t n = asset->mAvatarAsset->getEntityCount();
        for (size_t i = 0; i < n; i++) scene->addEntity(ents[i]);
        printf("GLB: Added %zu entities\n", n);
    } else {
        // FBX path: add native root + all created entities
        if (asset->nativeRoot) scene->addEntity(asset->nativeRoot);
        for (auto e : asset->entities) {
            if (e) scene->addEntity(e);
        }
        printf("FBX: Added %zu entities (plus root)\n", asset->entities.size());
    }
}

static filament::Material* loadMaterial(filament::Engine* engine, const char* path) {
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file.is_open()) {
        printf("ERROR: Could not open %s\n", path);
        return nullptr;
    }
    std::streamsize size = file.tellg();
    file.seekg(0, std::ios::beg);
    std::vector<char> buffer((size_t)size);
    if (!file.read(buffer.data(), size)) {
        printf("ERROR: Failed reading %s\n", path);
        return nullptr;
    }

    auto* mat = filament::Material::Builder()
        .package(buffer.data(), buffer.size())
        .build(*engine);

    if (!mat) {
        printf("ERROR: Material build failed for %s\n", path);
    }
    return mat;
}
void MaterialDeleter::operator()(filament::Material* m) const noexcept {
    if (engine && m) engine->destroy(m);
}

bool App::loadMaterialsFromYaml(const YAML::Node& root)
{
    if (!root["materials"]) {
        printf("No materials section in YAML\n");
        return false;
    }

    YAML::Node mats = root["materials"];

    for (auto it = mats.begin(); it != mats.end(); ++it)
    {
        std::string matId   = it->first.as<std::string>();
        std::string matFile = it->second.as<std::string>();

        if (runtime_context->mMaterials.find(matId) != runtime_context->mMaterials.end())
            continue;

        filament::Material* mat = loadMaterial(mEngine, matFile.c_str());
        if (!mat) {
            printf("Failed to load material %s\n", matFile.c_str());
            return false;
        }


        runtime_context->mMaterials.emplace(
            matId,
            MaterialPtr(mat, MaterialDeleter{mEngine})
        );        
        printf("Loaded material id='%s' file='%s'\n", matId.c_str(), matFile.c_str());
    }

    return true;
}

bool App::buildObjectsFromYaml(const YAML::Node& root) {
    auto objs = root["init_render_objects"];
    if (!objs || !objs.IsSequence()) return false;

    for (const auto& node : objs) {
        // key in YAML: use_builder
        if (!node["use_builder"]) {
            printf("Object missing use_builder\n");
            continue;
        }
        std::string key = node["use_builder"].as<std::string>();
        printf("Building object: %s\n", key.c_str());
        auto obj = ObjectFactory::instance().create(key);
        if (!obj) {
            printf("Unknown builder: %s\n", obj->name().c_str());
            continue;
        }

        if (!obj->configure(node)) {
            printf("Configure failed for builder: %s\n", key.c_str());
            continue;
        }
        if (!obj->build(mEngine, mScene, runtime_context.get())) {
            printf("Build failed for object: %s\n", obj->name().c_str());
            continue;
        }

        mRenderObjects.emplace(node["name"].as<std::string>(), std::move(obj)); // keep alive
        mRenderObjects[node["name"].as<std::string>()]->postBuild(mEngine, mScene, runtime_context.get());

    }
    return true;
}


void App::init(void* nativeWindow, uint32_t width, uint32_t height) {
    mEngine = filament::Engine::create(filament::Engine::Backend::VULKAN);
    mSwapChain = mEngine->createSwapChain(nativeWindow);
    mRenderer = mEngine->createRenderer();
    mScene = mEngine->createScene();

    filament::Renderer::ClearOptions clearOptions;
    clearOptions.clearColor = {0.2f, 0.2f, 0.2f, 1.0f};
    clearOptions.clear = true;
    mRenderer->setClearOptions(clearOptions);


    runtime_context->mView = mEngine->createView();
    runtime_context->mView->setScene(mScene);

    runtime_context->mView->setViewport(filament::Viewport(0, 0, width, height));


    // Light
    mLightEntity = utils::EntityManager::get().create();
    filament::LightManager::Builder(filament::LightManager::Type::SUN)
        .color(filament::LinearColor(1.0f, 1.0f, 1.0f))
        .intensity(100000.0f)
        .direction({0.5f, -1.0f, -0.5f})
        .castShadows(true)
        .build(*mEngine, mLightEntity);
    mScene->addEntity(mLightEntity);


    YAML::Node config = YAML::LoadFile("/mnt/win_disk/Users/Micro/Desktop/relational_being_infrastructure/frameworks/Infrastructure-Avatar-Copresence/frameworks/filament/configurations/op_human_avatar_mapping.yaml");

    if (!loadMaterialsFromYaml(config)) {
        printf("Material loading failed\n");
        return;
    }

    buildObjectsFromYaml(config);
    loadPlayPlanFromYaml(config);


    printf("Init completed successfully.\n");

    mPool = std::make_unique<ThreadPool>(std::max(1u, std::thread::hardware_concurrency()));

}


void App::postInitialization(){
    cache_bone_rest(runtime_context, mEngine, "J_Bip_C_Hips");
    cache_bone_rest(runtime_context, mEngine, "J_Bip_C_Spine");
    cache_bone_rest(runtime_context, mEngine, "J_Bip_C_Chest");
    cache_bone_rest(runtime_context, mEngine, "J_Bip_C_Neck");
    cache_bone_rest(runtime_context, mEngine, "J_Bip_C_Head");

    cache_bone_rest(runtime_context, mEngine, "J_Bip_L_UpperArm");
    cache_bone_rest(runtime_context, mEngine, "J_Bip_L_LowerArm");
    cache_bone_rest(runtime_context, mEngine, "J_Bip_R_UpperArm");
    cache_bone_rest(runtime_context, mEngine, "J_Bip_R_LowerArm");
}

bool App::loadPlayPlanFromYaml(const YAML::Node& root) {
    runtime_context->mPlayPlan.clear();
    auto plan = root["play_plan"];
    if (!plan) return true;               // optional
    if (!plan.IsSequence()) return false;

    for (const auto& row : plan) {
        if (!row.IsSequence()) return false;
        std::vector<std::string> stage;
        for (const auto& item : row) {
            stage.push_back(item.as<std::string>());
        }
        runtime_context->mPlayPlan.push_back(std::move(stage));
    }
    return true;
}

void App::runStage(const std::vector<std::string>& stage, double dt) {
    // Filter missing objects
    std::vector<ObjectRender*> tasks;
    tasks.reserve(stage.size());
    for (const auto& name : stage) {
        auto it = runtime_context->mRenderObjects.find(name);
        if (it == runtime_context->mRenderObjects.end()) {
            printf("play_plan: unknown object '%s'\n", name.c_str());
            continue;
        }
        tasks.push_back(it->second.get());
    }
    if (tasks.empty()) return;

    // Stage size 1: run directly on render thread
    if (tasks.size() == 1) {
        tasks[0]->tick(dt, mEngine, mScene, runtime_context.get());
        return;
    }

    // Stage size > 1: dispatch to pool + barrier wait
    mPool->reset_done();
    for (auto* obj : tasks) {
        mPool->enqueue([=] {
            // IMPORTANT: obj->tick must not call Filament APIs if it runs here.
            obj->tick(dt, /*engine*/nullptr, /*scene*/nullptr, runtime_context.get());
        });
    }
    mPool->wait_count(tasks.size());
}


void App::render() {
    double dt = 0.016; // replace with real timer

    for (const auto& stage : runtime_context->mPlayPlan) {
        if (stage.empty()) continue;
        runStage(stage, dt);
    }

    if (mRenderer->beginFrame(mSwapChain)) {
        mRenderer->render(runtime_context->mView);
        mRenderer->endFrame();
    }

}


void App::cleanup() {
    cv::destroyAllWindows();
    if (runtime_context && runtime_context->camera.isOpened()) {
        runtime_context->camera.release();
    }
    
    if (mEngine) {
        if (mLightEntity) mEngine->destroy(mLightEntity);

        if (runtime_context->mNameManager) delete runtime_context->mNameManager;
        if (runtime_context->mView) mEngine->destroy(runtime_context->mView);
        if (mScene) mEngine->destroy(mScene);

        if (mRenderer) mEngine->destroy(mRenderer);
        if (mSwapChain) mEngine->destroy(mSwapChain);
        Engine::destroy(&mEngine);
    }
}

