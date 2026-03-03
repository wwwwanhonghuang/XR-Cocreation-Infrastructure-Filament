// CameraBuilder.cpp
#include <object_renders/CameraBuilder.hpp>
#include <render/registration.hpp>
#include <memory>

#include <memory>
#include <string>

bool CameraBuilder::configure(const YAML::Node& node) {
    if (!node["name"] || !node["width"] || !node["height"]) return false;
    mName = node["name"].as<std::string>();
    width = node["width"].as<uint32_t>();
    height = node["height"].as<uint32_t>();
    printf("width = %d, height=%d\n",width, height);
    return true;
}

bool CameraBuilder::build(filament::Engine* engine,
                                filament::Scene* scene,
                                RuntimeContext* runtime) {
    mCameraEntity = utils::EntityManager::get().create();
    mCamera = engine->createCamera(mCameraEntity);

    runtime->mView->setCamera(mCamera);
    mCamera->setProjection(45.0, (double)width / height, 0.1, 100.0);


    filament::math::float3 target = {0.0f, 0.3f, 0.0f};
    float radius = 2.0f;
    float yaw = -M_PI / 2.0f;
    float pitch = 0.1f;
    runtime->cameraController = std::make_unique<FilaCameraController>(
        mCamera, runtime->mView, target, radius, pitch, yaw
    );
    runtime->cameraController->update();

    runtime->mRenderObjects.emplace(mName, this);

    return true;
}
void CameraBuilder::postBuild(filament::Engine* engine,
                           filament::Scene* scene,
                           RuntimeContext* runtime)
{

}

void CameraBuilder::tick(double dt,
            filament::Engine* engine,
            filament::Scene* scene,
            RuntimeContext* runtime) {

}
REGISTER_RENDER_OBJECT("CameraBuilder", CameraBuilder);