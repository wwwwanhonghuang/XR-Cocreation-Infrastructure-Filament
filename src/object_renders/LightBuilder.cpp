// LightBuilder.cpp
#include <object_renders/LightBuilder.hpp>
#include <render/registration.hpp>

#include <utils/EntityManager.h>
#include <filament/Engine.h>
#include <filament/Scene.h>
#include <filament/LightManager.h>
#include <filament/Color.h>

#include <math/vec3.h>

#include <string>
#include <algorithm>
#include <cstdio>

static bool parseVec3(const YAML::Node& n, filament::math::float3& out) {
    if (!n || !n.IsSequence() || n.size() != 3) return false;
    out.x = n[0].as<float>();
    out.y = n[1].as<float>();
    out.z = n[2].as<float>();
    return true;
}

static bool parseBool(const YAML::Node& n, bool& out) {
    if (!n) return false;
    out = n.as<bool>();
    return true;
}

static bool parseFloat(const YAML::Node& n, float& out) {
    if (!n) return false;
    out = n.as<float>();
    return true;
}

static std::string toLower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c){ return (unsigned char)std::tolower(c); });
    return s;
}

bool LightBuilder::configure(const YAML::Node& node) {
    if (!node["name"]) return false;
    mName = node["name"].as<std::string>();

    // Defaults (match your previous hard-coded values)
    mIntensity   = 100000.0f;
    mCastShadows = true;
    mDirection   = filament::math::float3{0.5f, -1.0f, -0.5f};
    mColorLinear = filament::LinearColor(1.0f, 1.0f, 1.0f);

    // intensity
    (void)parseFloat(node["intensity"], mIntensity);

    // cast_shadow
    (void)parseBool(node["cast_shadow"], mCastShadows);

    // direction: [x, y, z]
    (void)parseVec3(node["direction"], mDirection);

    // color parsing
    // color_type: "linear" (supported now). You can extend to "sRGB" later if needed.
    if (node["color_type"]) {
        mColorType = toLower(node["color_type"].as<std::string>());
    } else {
        mColorType = "linear";
    }

    filament::math::float3 cv{1.0f, 1.0f, 1.0f};
    (void)parseVec3(node["color_values"], cv);

    if (mColorType == "linear") {
        mColorLinear = filament::LinearColor(cv.x, cv.y, cv.z);
    } else {
        // Fallback: treat unknown as linear (avoid surprising behavior)
        printf("[LightBuilder] Warning: unknown color_type='%s', treating as linear\n",
               mColorType.c_str());
        mColorLinear = filament::LinearColor(cv.x, cv.y, cv.z);
        mColorType = "linear";
    }

    return true;
}

bool LightBuilder::build(filament::Engine* engine,
                         filament::Scene* scene,
                         RuntimeContext* runtime) {
    (void)runtime;
    if (!engine || !scene) return false;

    mLightEntity = utils::EntityManager::get().create();

    filament::LightManager::Builder(filament::LightManager::Type::SUN)
        .color(mColorLinear)
        .intensity(mIntensity)
        .direction(mDirection)
        .castShadows(mCastShadows)
        .build(*engine, mLightEntity);

    scene->addEntity(mLightEntity);
    return true;
}

void LightBuilder::postBuild(filament::Engine* engine,
                             filament::Scene* scene,
                             RuntimeContext* runtime) {
    (void)engine; (void)scene; (void)runtime;
}

REGISTER_RENDER_OBJECT("LightBuilder", LightBuilder);