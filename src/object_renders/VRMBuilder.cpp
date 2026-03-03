// VRMBuilder.cpp
#include <object_renders/VRMBuilder.hpp>
#include <render/registration.hpp>
#include <objects/FilaMesh.hpp>
#include <filament/Engine.h>
#include <filament/Material.h>
#include <filament/Scene.h>
#include <filament/IndexBuffer.h>
#include <gltfio/materials/uberarchive.h>
#include <motion_capture/common/utils.hpp>
#include <utils/asset_loader/vrm_asset_loader.hpp>
#include <memory>
#include <motion_capture/op_kp_avatar_mapping.hpp>


filament::Material* getMaterial(RuntimeContext* runtime, const std::string& id);
//std::shared_ptr<YourFloorType> createFloor(filament::Engine*, filament::Material*);

bool VRMBuilder::configure(const YAML::Node& node) {
    if (!node["name"] || !node["material"]) return false;
    mName = node["name"].as<std::string>();
    mMaterialId = node["material"].as<std::string>();
    mFilePath = node["path"].as<std::string>();
    
    return true;
}

bool VRMBuilder::build(filament::Engine* engine,
                                filament::Scene* scene,
                                RuntimeContext* runtime) {
    auto* mAvatarMaterial = getMaterial(runtime, mMaterialId);
    if (!mAvatarMaterial) return false;

    // // example: floor->getEntity()
    // engine->getTransformManager().create(floor->getEntity());
    // scene->addEntity(floor->getEntity());
    // return true;

    
    // Template MI for FBX loader (loader will clone per mesh and bind textures)
    auto* mAvatarTemplateMI = mAvatarMaterial->createInstance();
    if (!mAvatarTemplateMI) {
        printf("ERROR: Failed to create avatar template MaterialInstance\n");
        return false;
    }
    mAvatarTemplateMI->setParameter("baseColorFactor", filament::math::float4{1,1,1,1});
    // mAvatarTemplateMI->setParameter("roughness", 0.5f);
    // mAvatarTemplateMI->setParameter("metallic", 0.0f);


    // ----------------------------
    // AVATAR (VRM)
    // ----------------------------
    mAvatarAsset = setup_vrm_asset(
        mFilePath,
        runtime,
        engine,
        scene
    );
    if (!mAvatarAsset) {
        printf("ERROR: Failed to load FBX asset!\n");
        return false;
    }

    // Scale root
    {
        utils::Entity root = mAvatarAsset->getRoot();
        auto& tcm = engine->getTransformManager();
        auto ti = tcm.getInstance(root);
        if (ti) {
            filament::math::mat4f scale = filament::math::mat4f::scaling(1.0f);
            filament::math::mat4f translate = filament::math::mat4f::translation(
                filament::math::float3{0.0f, -0.5f, 0.5f}   // Z offset
            );

            filament::math::mat4f xform = translate * scale;  // ORDER MATTERS
            tcm.setTransform(ti, xform);
        }
    }

    {
        if (mAvatarAsset->nativeRoot) scene->addEntity(mAvatarAsset->nativeRoot);
        for (auto e : mAvatarAsset->entities) {
            if (e) scene->addEntity(e);
        }
        printf("FBX: Added %zu entities (+ root)\n", mAvatarAsset->entities.size());
    }

    runtime->mObjects.emplace(mName, mAvatarAsset);
    runtime->mRenderObjects.emplace(mName, this);
    
    return true;
}
void VRMBuilder::postBuild(filament::Engine* engine,
                           filament::Scene* scene,
                           RuntimeContext* runtime)
{
    printf("VRM postBuild: listing bones...\n");
    list_all_bones(runtime);


}

void VRMBuilder::tick(double dt,
        filament::Engine* engine,
        filament::Scene* scene,
        RuntimeContext* runtime) {
    
    if (mAvatarAsset) {
        //test_rotation(runtime_context, mEngine);
        if (runtime->lastPoseResult.numPeople > 0 &&
            !runtime->lastPoseResult.keypoints.empty()) {
            drive_upper_body(
                    runtime,
                    engine,
                    runtime->lastPoseResult.keypoints,
                    runtime->lastPoseResult.numPeople,
                    runtime->currentFrame.cols
            );
        }

        // This recalculates the skeleton and prepares the GPU buffers
        mAvatarAsset->mAnimator->updateBoneMatrices();
    }

}
REGISTER_RENDER_OBJECT("VRMBuilder", VRMBuilder);