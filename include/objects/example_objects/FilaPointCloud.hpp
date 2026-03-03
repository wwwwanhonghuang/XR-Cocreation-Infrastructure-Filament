#pragma once

#include <filament/Engine.h>
#include <filament/VertexBuffer.h>
#include <filament/IndexBuffer.h>
#include <filament/RenderableManager.h>
#include <filament/TransformManager.h>
#include <filament/Material.h>
#include <utils/EntityManager.h>
#include <math/vec3.h>
#include <math/vec4.h>
#include <vector>
#include <objects/FilaObject.hpp>

class PointCloud: public FilaObject {
public:
    PointCloud(
        filament::Engine* engine,
        filament::Material* material,
        const std::vector<filament::math::float3>& points,
        float ballRadius = 0.012f,
        filament::math::float4 color = {0.1f, 0.3f, 1.0f, 1.0f}
    );

    ~PointCloud();

    utils::Entity getEntity() const { return mEntity; }

    // Move entire cloud in world space
    void setTranslation(filament::math::float3 offset);

private:
    filament::VertexBuffer*        mVB       = nullptr;
    filament::IndexBuffer*         mIB       = nullptr;
    filament::MaterialInstance*    mMI       = nullptr;
    utils::Entity                  mEntity;
};

// Factory function
PointCloud* create_point_cloud_from_3d_points(
    filament::Engine* engine,
    filament::Material* material,
    const std::vector<filament::math::float3>& points,
    float ballRadius = 0.012f,
    filament::math::float4 color = {0.1f, 0.3f, 1.0f, 1.0f}
);
