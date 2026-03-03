// InfiniteFloorBuilder.cpp
#include <object_renders/InfiniteFloorBuilder.hpp>
#include <render/registration.hpp>
#include<cstring>
#include <objects/FilaMesh.hpp>
#include <filament/Engine.h>
#include <filament/Material.h>
#include <filament/Scene.h>
#include <filament/IndexBuffer.h>

#include <context/RuntimeContextManager.hpp>
// your existing helpers:
filament::Material* getMaterial(RuntimeContext* runtime, const std::string& id);
//std::shared_ptr<YourFloorType> createFloor(filament::Engine*, filament::Material*);

bool InfiniteFloorBuilder::configure(const YAML::Node& node) {
    if (!node["name"] || !node["material"]) return false;
    mName = node["name"].as<std::string>();
    mMaterialId = node["material"].as<std::string>();
    return true;
}

std::unique_ptr<FilaMesh> createFloor(filament::Engine* engine, filament::Material* baseMaterial) {

    // Geometry
    struct SimpleVertex { filament::math::float3 pos; };
    static const SimpleVertex VERTS[] = {
        {{-100, -0.5f, -100}}, {{ 100, -0.5f, -100}},
        {{ 100, -0.5f,  100}}, {{-100, -0.5f,  100}}
    };

    static const uint16_t INDICES[] = { 0, 2, 1, 2, 0, 3 };

    // Buffers
    auto* mFloorVertexBuffer = filament::VertexBuffer::Builder()
        .vertexCount(4).bufferCount(1)
        .attribute(filament::VertexAttribute::POSITION, 0, filament::VertexBuffer::AttributeType::FLOAT3, 0, sizeof(SimpleVertex))
        .build(*engine);
    mFloorVertexBuffer->setBufferAt(*engine, 0, filament::VertexBuffer::BufferDescriptor(VERTS, sizeof(VERTS), nullptr));

    auto* mFloorIndexBuffer = filament::IndexBuffer::Builder().indexCount(6).bufferType(filament::IndexBuffer::IndexType::USHORT).build(*engine);
    mFloorIndexBuffer->setBuffer(*engine, filament::IndexBuffer::BufferDescriptor(INDICES, sizeof(INDICES), nullptr));

    auto* mFloorMaterialInstance = baseMaterial->createInstance();
    mFloorMaterialInstance->setParameter("baseColor", filament::RgbType::LINEAR, {1.0f, 0.0f, 0.0f});

    // --- 3. Integration ---
    std::unique_ptr<FilaMesh> floor = std::make_unique<FilaMesh>(engine);
    
    // Register the primitive for lifecycle management (cleanup)
    floor->addPrimitive(0, mFloorVertexBuffer, mFloorIndexBuffer, mFloorMaterialInstance);

    // Use the multi-primitive builder
    floor->prepare(1) // We only have 1 part for the floor
        .boundingBox({ {0, -0.5f, 0}, {100, 0.1f, 100} })
        .material(0, mFloorMaterialInstance)
        .geometry(0, filament::RenderableManager::PrimitiveType::TRIANGLES, mFloorVertexBuffer, mFloorIndexBuffer, 0, 6)
        .culling(false)
        .build(*engine, floor->getEntity());
        // Ensure it has a transform!
    // mEngine->getTransformManager().create(floor->getEntity());
    // mScene->addEntity(floor->getEntity());

    return floor;

}


bool InfiniteFloorBuilder::build(filament::Engine* engine,
                                filament::Scene* scene,
                                RuntimeContext* runtime) {
    auto* mat = getMaterial(runtime, mMaterialId);
    if (!mat) {
        printf("Cannot Find Material by ID: %s\n", mMaterialId.c_str());
        return false;
    }else{
        printf("Found Material, ID = %s\n", mMaterialId.c_str());
    }

    auto floor = createFloor(engine, mat);
    if (!floor) return false;

    engine->getTransformManager().create(floor->getEntity());
    scene->addEntity(floor->getEntity());
    runtime->mObjects.emplace(mName, std::move(floor));
    runtime->mRenderObjects.emplace(mName, this);

    return true;

}

REGISTER_RENDER_OBJECT("InfiniteFloorBuilder", InfiniteFloorBuilder);