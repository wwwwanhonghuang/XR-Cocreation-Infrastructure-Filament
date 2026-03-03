#ifndef FilaPoints
#define FilaPoints
#include <vector>
#include <filament/Engine.h>
#include <filament/TransformManager.h>
#include <objects/FilaMesh.hpp>

class FilaPoints : public FilaObject {
public:
    using FilaObject::FilaObject;

    // points: vector of (x, y, z) in range [0, 1]
    // scale: how much to spread the points out (e.g., 10.0f)
    void build(const std::vector<filament::math::float3>& points, float worldScale = 5.0f) {
        size_t count = points.size();
        
        // 1. Setup the "Proto-Sphere" (We can use a simple FilaMesh or raw buffers)
        // For brevity, let's assume you have a helper to create a sphere mesh entity
        // We will create the base instance here
        
        filament::RenderableManager::Builder(1)
            .count(count) // This triggers Instancing!
            .boundingBox({ {0.5f, 0.5f, 0.5f}, {0.5f, 0.5f, 0.5f} })
            .material(0, mBlueMaterialInstance)
            .geometry(0, RenderableManager::PrimitiveType::TRIANGLES, mSphereVB, mSphereIB)
            .build(*mEngine, mEntity);

        // 2. Set transforms for every instance
        auto& tm = mEngine->getTransformManager();
        tm.create(mEntity);
        
        for (size_t i = 0; i < count; ++i) {
            // Map (0,1) to centered world space (-scale/2, scale/2)
            filament::math::float3 pos = (points[i] - 0.5f) * worldScale;
            
            // In Filament, instances are accessed via the TransformManager
            auto instance = tm.getInstance(mEntity);
            // Note: For true high-performance per-instance transforms, 
            // you'd typically use a Uniform Buffer or Instance Buffer.
            // For ~1000 points, simple setTransform works.
            tm.setTransform(instance, filament::math::mat4f::translation(pos) * filament::math::mat4f::scaling(0.05f)); 
        }
    }
    
private:
    filament::MaterialInstance* mBlueMaterialInstance = nullptr;
    filament::VertexBuffer* mSphereVB = nullptr;
    filament::IndexBuffer* mSphereIB = nullptr;
};
#endif