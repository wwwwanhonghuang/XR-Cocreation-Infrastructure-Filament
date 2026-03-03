#include <objects/example_objects/FilaPointCloud.hpp>
#include <cmath>

static constexpr int STACKS = 4;
static constexpr int SLICES = 6;

struct ParticleVertex {
    filament::math::float3 position;
    filament::math::short4 tangent;
};

PointCloud::PointCloud(
    filament::Engine* engine,
    filament::Material* material,
    const std::vector<filament::math::float3>& points,
    float ballRadius,
    filament::math::float4 color)
    : FilaObject(engine)
{
    auto* vertices = new std::vector<ParticleVertex>();
    auto* indices  = new std::vector<uint32_t>();
    vertices->reserve(points.size() * (STACKS + 1) * (SLICES + 1));
    indices->reserve(points.size() * STACKS * SLICES * 6);

    const filament::math::short4 T = {0, 0, 0, 32767};

    // Build one UV sphere per point
    auto addSphere = [&](float cx, float cy, float cz) {
        uint32_t base = (uint32_t)vertices->size();

        for (int s = 0; s <= STACKS; s++) {
            float phi = M_PI * s / STACKS;
            for (int sl = 0; sl <= SLICES; sl++) {
                float theta = 2.0f * M_PI * sl / SLICES;
                float x = sinf(phi) * cosf(theta);
                float y = cosf(phi);
                float z = sinf(phi) * sinf(theta);
                vertices->push_back({
                    {cx + ballRadius * x,
                     cy + ballRadius * y,
                     cz + ballRadius * z},
                    T
                });
            }
        }

        for (int s = 0; s < STACKS; s++) {
            for (int sl = 0; sl < SLICES; sl++) {
                uint32_t a = base + s       * (SLICES + 1) + sl;
                uint32_t b = base + s       * (SLICES + 1) + sl + 1;
                uint32_t c = base + (s + 1) * (SLICES + 1) + sl;
                uint32_t d = base + (s + 1) * (SLICES + 1) + sl + 1;
                indices->insert(indices->end(), {a, c, b, b, c, d});
            }
        }
    };

    for (const auto& p : points) {
        addSphere(p.x, p.y, p.z);
    }

    // --- Vertex buffer ---
    mVB = filament::VertexBuffer::Builder()
        .vertexCount((uint32_t)vertices->size()).bufferCount(1)
        .attribute(filament::VertexAttribute::POSITION, 0,
            filament::VertexBuffer::AttributeType::FLOAT3,
            offsetof(ParticleVertex, position), sizeof(ParticleVertex))
        .attribute(filament::VertexAttribute::TANGENTS, 0,
            filament::VertexBuffer::AttributeType::SHORT4,
            offsetof(ParticleVertex, tangent), sizeof(ParticleVertex))
        .normalized(filament::VertexAttribute::TANGENTS, true)
        .build(*engine);

    mVB->setBufferAt(*engine, 0,
        filament::VertexBuffer::BufferDescriptor(
            vertices->data(),
            vertices->size() * sizeof(ParticleVertex),
            [](void*, size_t, void* user) {
                delete reinterpret_cast<std::vector<ParticleVertex>*>(user);
            }, vertices));

    // --- Index buffer ---
    mIB = filament::IndexBuffer::Builder()
        .indexCount((uint32_t)indices->size())
        .bufferType(filament::IndexBuffer::IndexType::UINT)
        .build(*engine);

    mIB->setBuffer(*engine,
        filament::IndexBuffer::BufferDescriptor(
            indices->data(),
            indices->size() * sizeof(uint32_t),
            [](void*, size_t, void* user) {
                delete reinterpret_cast<std::vector<uint32_t>*>(user);
            }, indices));

    // --- Material ---
    mMI = material->createInstance();
    mMI->setParameter("baseColor", color);

    // --- Compute bounding box from points ---
    filament::math::float3 bmin = points[0], bmax = points[0];
    for (const auto& p : points) {
        bmin = {std::min(bmin.x, p.x), std::min(bmin.y, p.y), std::min(bmin.z, p.z)};
        bmax = {std::max(bmax.x, p.x), std::max(bmax.y, p.y), std::max(bmax.z, p.z)};
    }
    filament::math::float3 center  = (bmin + bmax) * 0.5f;
    filament::math::float3 halfExt = (bmax - bmin) * 0.5f + filament::math::float3{ballRadius};

    // --- Renderable ---
    mEntity = utils::EntityManager::get().create();
    engine->getTransformManager().create(mEntity);

    filament::RenderableManager::Builder(1)
        .boundingBox({center, halfExt})
        .material(0, mMI)
        .geometry(0, filament::RenderableManager::PrimitiveType::TRIANGLES,
            mVB, mIB, 0, (uint32_t)indices->size())
        .culling(false)
        .build(*engine, mEntity);
}

PointCloud::~PointCloud() {
    if (mMI)     mEngine->destroy(mMI);
    if (mVB)     mEngine->destroy(mVB);
    if (mIB)     mEngine->destroy(mIB);
    if (mEntity) mEngine->destroy(mEntity);
}

void PointCloud::setTranslation(filament::math::float3 offset) {
    auto& tcm = mEngine->getTransformManager();
    auto ti   = tcm.getInstance(mEntity);
    tcm.setTransform(ti,
        filament::math::mat4f::translation(offset));
}

// --- Factory function ---
PointCloud* create_point_cloud_from_3d_points(
    filament::Engine* engine,
    filament::Material* material,
    const std::vector<filament::math::float3>& points,
    float ballRadius,
    filament::math::float4 color)
{
    return new PointCloud(engine, material, points, ballRadius, color);
}