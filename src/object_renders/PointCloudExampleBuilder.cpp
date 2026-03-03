// InfiniteFloorBuilder.cpp
#include <object_renders/PointCloudExampleBuilder.hpp>
#include <render/registration.hpp>
#include<cstring>
#include <objects/FilaMesh.hpp>
#include <filament/Engine.h>
#include <filament/Material.h>
#include <filament/Scene.h>
#include <filament/IndexBuffer.h>

#include <context/RuntimeContextManager.hpp>
#include <objects/example_objects/FilaPointCloud.hpp>

filament::Material* getMaterial(RuntimeContext* runtime, const std::string& id);


bool PointCloudExampleBuilder::configure(const YAML::Node& node) {
    if (!node["name"] || !node["material"]) return false;
    mName = node["name"].as<std::string>();
    mMaterialId = node["material"].as<std::string>();
    return true;
}

bool PointCloudExampleBuilder::build(filament::Engine* engine,
                                filament::Scene* scene,
                                RuntimeContext* runtime) {
    auto* mat = getMaterial(runtime, mMaterialId);
    if (!mat) {
        printf("Cannot Find Material by ID: %s\n", mMaterialId.c_str());
        return false;
    }else{
        printf("Found Material, ID = %s\n", mMaterialId.c_str());
    }

    std::vector<filament::math::float3> points;
    const float R = 0.4f, CY = 0.2f;
    const float goldenAngle = M_PI * (3.0f - sqrtf(5.0f));
    for (int i = 0; i < 500; i++) {
        float y = 1.0f - (i / 499.0f) * 2.0f;
        float r = sqrtf(1.0f - y * y);
        float t = goldenAngle * i;
        points.push_back({R * r * cosf(t), R * y + CY, R * r * sinf(t)});
    }

    // Create and add to scene
    PointCloud* mPointCloud = create_point_cloud_from_3d_points(engine, mat, points);
    mPointCloud->setTranslation({0.8f, 0.0f, 0.0f}); // shift right
    scene->addEntity(mPointCloud->getEntity());

    runtime->mObjects.emplace(mName, mPointCloud);
    runtime->mRenderObjects.emplace(mName, this);
    return true;

}

void PointCloudExampleBuilder::tick(double dt,
                filament::Engine* engine,
                filament::Scene* scene,
                RuntimeContext* runtime)
{
    // default no-op
}
REGISTER_RENDER_OBJECT("PointCloudExampleBuilder", PointCloudExampleBuilder);
