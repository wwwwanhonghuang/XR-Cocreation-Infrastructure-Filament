// CameraBuilder.hpp
#pragma once
#include <render/ObjectRender.hpp>
#include <string>
#include <context/RuntimeContext.hpp>
#include <filament/Engine.h>
#include <filament/Scene.h>
#include <filament/Camera.h>
class CameraBuilder : public ObjectRender {
public:
    bool configure(const YAML::Node& node) override;
    bool build(filament::Engine* engine,
               filament::Scene* scene,
               RuntimeContext* runtime) override;

    const std::string& name() const override { return mName; }
    virtual void postBuild(filament::Engine* engine,
                           filament::Scene* scene,
                           RuntimeContext* runtime) override;
    void tick(double dt,
            filament::Engine* engine,
            filament::Scene* scene,
            RuntimeContext* runtime) override;
private:
    std::string mName;
    filament::Camera* mCamera = nullptr;
    utils::Entity mCameraEntity;
    uint32_t width;
    uint32_t height;
};