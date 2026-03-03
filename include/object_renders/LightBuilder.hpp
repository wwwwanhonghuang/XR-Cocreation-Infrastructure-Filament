// LightBuilder.hpp
#pragma once
#include <render/ObjectRender.hpp>
#include <string>
#include <context/RuntimeContext.hpp>
#include <filament/Engine.h>
#include <filament/Scene.h>
#include <filament/Camera.h>
class LightBuilder : public ObjectRender {
public:
    bool configure(const YAML::Node& node) override;
    bool build(filament::Engine* engine,
               filament::Scene* scene,
               RuntimeContext* runtime) override;

    const std::string& name() const override { return mName; }
    virtual void postBuild(filament::Engine* engine,
                           filament::Scene* scene,
                           RuntimeContext* runtime) override;

private:
    std::string mName;
    utils::Entity mLightEntity;
    float mIntensity   = 100000.0f;
    bool mCastShadows = true;
    filament::math::float3 mDirection   = filament::math::float3{0.5f, -1.0f, -0.5f};
    filament::LinearColor mColorLinear = filament::LinearColor(1.0f, 1.0f, 1.0f);
    std::string mColorType = "linear";


};

