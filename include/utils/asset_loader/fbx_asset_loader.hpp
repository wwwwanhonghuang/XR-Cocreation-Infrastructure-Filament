#ifndef FBX_ASSET_LOADER_HPP
#define FBX_ASSET_LOADER_HPP
#include "stb_image.h"


#include <memory>
#include <string>
#include <vector>
#include <unordered_map>
#include <cstdint>
#include <cstdio>
#include <cmath>
#include <algorithm>

// Filament
#include <filament/Engine.h>
#include <filament/VertexBuffer.h>
#include <filament/IndexBuffer.h>
#include <filament/RenderableManager.h>
#include <filament/TransformManager.h>
#include <filament/MaterialInstance.h>
#include <filament/Texture.h>
#include <filament/TextureSampler.h>
// Utils
#include <utils/EntityManager.h>
#include <utils/Entity.h>
#include <utils/NameComponentManager.h>
#include <math/mat4.h>
#include <math/vec3.h>

// Assimp
#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>

// Project
#include <objects/FilaAsset.hpp>
#include <context/RuntimeContext.hpp>

#include <geometry/SurfaceOrientation.h>

struct MeshBuffers {
    filament::VertexBuffer* vb = nullptr;
    filament::IndexBuffer*  ib = nullptr;
    uint32_t indexCount = 0;
    filament::Aabb aabb{};
    bool hasUv0 = false;
    bool hasTangents = false;
};
// ---------------- helpers ----------------

inline filament::math::mat4f toFilament(const aiMatrix4x4& m) {
    // Keep consistent with your previous mapping.
    return filament::math::mat4f(
        m.a1, m.b1, m.c1, m.d1,
        m.a2, m.b2, m.c2, m.d2,
        m.a3, m.b3, m.c3, m.d3,
        m.a4, m.b4, m.c4, m.d4
    );
}
static const aiTexture* resolveAnyTexture(const aiScene* scene, const aiString& texPath) {
    if (!scene) return nullptr;
    const char* s = texPath.C_Str();
    if (!s || !s[0]) return nullptr;

    // 1) Classic "*0" form
    if (s[0] == '*') {
        int idx = std::atoi(s + 1);
        if (idx >= 0 && idx < (int)scene->mNumTextures) return scene->mTextures[idx];
    }

    // 2) Embedded-by-name (works for "temp.fbm/Image_0.jpg" in many cases)
    if (const aiTexture* t = scene->GetEmbeddedTexture(s)) {
        return t;
    }

    // 3) Try basename match (e.g., "Image_0.jpg")
    std::string str = s;
    size_t pos = str.find_last_of("/\\");
    if (pos != std::string::npos) {
        std::string base = str.substr(pos + 1);
        if (const aiTexture* t2 = scene->GetEmbeddedTexture(base.c_str())) {
            return t2;
        }
    }

    // 4) Not embedded (likely truly external)
    return nullptr;
}

static const aiTexture* resolveAssimpTexture(const aiScene* scene, const aiString& path) {
    if (!scene) return nullptr;

    const char* s = path.C_Str();
    if (!s || s[0] == '\0') return nullptr;

    // Embedded textures are referenced as "*0", "*1", ...
    if (s[0] == '*') {
        int idx = atoi(s + 1);
        if (idx >= 0 && idx < (int)scene->mNumTextures) {
            return scene->mTextures[idx];
        }
    }
    return nullptr; // external path handled elsewhere (optional)
}

static filament::Texture* loadEmbeddedTexture2D(
    filament::Engine* engine,
    const aiTexture* tex,
    bool srgb = true
) {
    if (!engine || !tex) return nullptr;

    int w = 0, h = 0, comp = 0;
    unsigned char* rgba = nullptr;

    // Filament callback type
    using ReleaseFn = void(*)(void*, size_t, void*);

    // Two concrete release functions (must be non-capturing)
    auto stbiRelease = [](void* p, size_t, void*) { stbi_image_free(p); };
    auto mallocRelease = [](void* p, size_t, void*) { std::free(p); };

    ReleaseFn release = stbiRelease; // default

    if (tex->mHeight == 0) {
        const unsigned char* bytes = reinterpret_cast<const unsigned char*>(tex->pcData);
        const int size = (int)tex->mWidth;

        rgba = stbi_load_from_memory(bytes, size, &w, &h, &comp, 4);
        if (!rgba) {
            printf("stbi_load_from_memory failed for embedded texture '%s'\n",
                   tex->mFilename.C_Str());
            return nullptr;
        }
        release = stbiRelease;
    } else {
        w = (int)tex->mWidth;
        h = (int)tex->mHeight;

        rgba = (unsigned char*)std::malloc((size_t)w * h * 4);
        if (!rgba) return nullptr;

        const aiTexel* src = tex->pcData;
        for (int i = 0; i < w * h; i++) {
            rgba[i*4 + 0] = src[i].r;
            rgba[i*4 + 1] = src[i].g;
            rgba[i*4 + 2] = src[i].b;
            rgba[i*4 + 3] = src[i].a;
        }
        release = mallocRelease;
    }

    using namespace filament;

    Texture::InternalFormat fmt = srgb
        ? Texture::InternalFormat::SRGB8_A8
        : Texture::InternalFormat::RGBA8;

    Texture* filamentTex = Texture::Builder()
        .sampler(Texture::Sampler::SAMPLER_2D)
        .width((uint32_t)w)
        .height((uint32_t)h)
        .levels(1)
        .format(fmt)
        .build(*engine);

    filamentTex->setImage(*engine, 0, Texture::PixelBufferDescriptor(
        rgba, (size_t)w * h * 4,
        Texture::Format::RGBA,
        Texture::Type::UBYTE,
        release,
        nullptr
    ));

    return filamentTex;
}
// For your Filament: Aabb has center() and extent() methods.
static filament::Aabb computeAabb(const aiMesh* mesh) {
    filament::math::float3 minv{+INFINITY, +INFINITY, +INFINITY};
    filament::math::float3 maxv{-INFINITY, -INFINITY, -INFINITY};

    for (unsigned i = 0; i < mesh->mNumVertices; i++) {
        const aiVector3D& p = mesh->mVertices[i];
        minv.x = std::min(minv.x, p.x); minv.y = std::min(minv.y, p.y); minv.z = std::min(minv.z, p.z);
        maxv.x = std::max(maxv.x, p.x); maxv.y = std::max(maxv.y, p.y); maxv.z = std::max(maxv.z, p.z);
    }

    filament::math::float3 center = (minv + maxv) * 0.5f;
    filament::math::float3 halfExtent = (maxv - minv) * 0.5f;

    // Aabb ctor usually takes center + extent
    return filament::Aabb{center, halfExtent};
}
static MeshBuffers buildMeshBuffers(filament::Engine* engine, const aiMesh* mesh) {
    using namespace filament;
    using namespace filament::math;

    MeshBuffers out{};
    const uint32_t vcount = (uint32_t)mesh->mNumVertices;

    // ----------------------------
    // 1) Find which UV channel exists
    // ----------------------------
    int uvChannel = -1;
    for (unsigned c = 0; c < AI_MAX_NUMBER_OF_TEXTURECOORDS; c++) {
        if (mesh->HasTextureCoords(c)) { uvChannel = (int)c; break; }
    }
    const bool hasUV0 = (uvChannel >= 0);
    out.hasUv0 = hasUV0;

    // Normals
    const bool hasN = mesh->HasNormals();

    // NOTE: we do NOT trust Assimp tangents to match Filament packing.
    // We'll compute Filament tangent quats via SurfaceOrientation if we have normals + UVs.
    const bool canComputeTangents = hasN && hasUV0;
    out.hasTangents = canComputeTangents;

    if (!hasUV0) {
        printf("WARN: mesh has NO UV channels (cannot texture correctly). vcount=%u\n", vcount);
    }
    if (!hasN) {
        printf("WARN: mesh has NO normals (lit shading will be wrong).\n");
    }

    // ----------------------------
    // 2) Indices (triangulated)
    // ----------------------------
    uint32_t icount = 0;
    for (unsigned f = 0; f < mesh->mNumFaces; f++) {
        const aiFace& face = mesh->mFaces[f];
        if (face.mNumIndices == 3) icount += 3;
    }
    out.indexCount = icount;

    std::vector<uint32_t> indices;
    indices.reserve(icount);
    for (unsigned f = 0; f < mesh->mNumFaces; f++) {
        const aiFace& face = mesh->mFaces[f];
        if (face.mNumIndices != 3) continue;
        indices.push_back((uint32_t)face.mIndices[0]);
        indices.push_back((uint32_t)face.mIndices[1]);
        indices.push_back((uint32_t)face.mIndices[2]);
    }

    // ----------------------------
    // 3) CPU vertex arrays
    // ----------------------------
    std::vector<float3> positions(vcount);
    std::vector<float2> uvs(vcount, float2{0,0});
    std::vector<float3> normals(vcount, float3{0,0,1});

    for (uint32_t i = 0; i < vcount; i++) {
        const aiVector3D& p = mesh->mVertices[i];
        positions[i] = { p.x, p.y, p.z };

        if (hasUV0) {
            const aiVector3D& t = mesh->mTextureCoords[uvChannel][i];
            // Many FBX need V flip. If your texture appears upside down, switch this:
            // uvs[i] = { t.x, 1.0f - t.y };
            uvs[i] = { t.x, t.y };
        }

        if (hasN) {
            const aiVector3D& n = mesh->mNormals[i];
            normals[i] = normalize(float3{ n.x, n.y, n.z });
        }
    }

    // ----------------------------
    // 4) Compute Filament tangent quats (optional but needed for full lit)
    // ----------------------------
    std::vector<float4> packedTangents(vcount, float4{0,0,0,1}); // (qx,qy,qz,qw) in FLOAT4 slot

    if (canComputeTangents) {
        // We need "tangent directions + handedness sign" as input to SurfaceOrientation.
        // We'll derive a tangent direction from UV gradients is complex; luckily Assimp can generate tangents.
        // So: REQUIRE aiProcess_CalcTangentSpace OR compute tangents ourselves.
        //
        // Best: ensure importer uses aiProcess_CalcTangentSpace and mesh->HasTangentsAndBitangents().
        if (!mesh->HasTangentsAndBitangents()) {
            printf("WARN: mesh has UV+N but no tangents from Assimp; cannot compute SurfaceOrientation tangents.\n");
        } else {
            std::vector<float4> tangentTS(vcount); // (tx,ty,tz,sign)
            for (uint32_t i = 0; i < vcount; i++) {
                aiVector3D T = mesh->mTangents[i];
                aiVector3D B = mesh->mBitangents[i];
                float3 t = normalize(float3{T.x, T.y, T.z});
                float3 b = normalize(float3{B.x, B.y, B.z});
                float3 n = normals[i];

                // handedness sign: +1 or -1
                float sign = (dot(cross(n, t), b) < 0.0f) ? -1.0f : 1.0f;
                tangentTS[i] = float4{ t.x, t.y, t.z, sign };
            }

            using filament::geometry::SurfaceOrientation;
            SurfaceOrientation* so = SurfaceOrientation::Builder()
                .vertexCount(vcount)
                .normals(normals.data())
                .tangents(tangentTS.data())
                .build();

            if (!so) {
                printf("ERROR: SurfaceOrientation build() returned null\n");
            } else {
                std::vector<quatf> quats(vcount);
                so->getQuats(quats.data(), vcount);
                delete so;

                for (uint32_t i = 0; i < vcount; i++) {
                    const quatf& q = quats[i];
                    packedTangents[i] = float4{ q.x, q.y, q.z, q.w };
                }
            }
        }
    }

    // ----------------------------
    // 5) Create VertexBuffer with only the attributes we truly have
    // ----------------------------
    // For "full model" lit+textured, you WANT all 3. But we guard so it doesn't explode.
    const bool emitUV  = hasUV0;
    const bool emitTan = canComputeTangents && mesh->HasTangentsAndBitangents();

    uint8_t bufferCount = 1;  // positions always
    if (emitTan) bufferCount++;
    if (emitUV)  bufferCount++;

    VertexBuffer::Builder vbBuilder;
    vbBuilder.vertexCount(vcount).bufferCount(bufferCount);

    uint8_t slot = 0;
    vbBuilder.attribute(VertexAttribute::POSITION, slot,
        VertexBuffer::AttributeType::FLOAT3, 0, sizeof(float3));
    slot++;

    uint8_t tanSlot = 0xFF;
    uint8_t uvSlot  = 0xFF;

    if (emitTan) {
        tanSlot = slot;
        vbBuilder.attribute(VertexAttribute::TANGENTS, tanSlot,
            VertexBuffer::AttributeType::FLOAT4, 0, sizeof(float4));
        slot++;
    }
    if (emitUV) {
        uvSlot = slot;
        vbBuilder.attribute(VertexAttribute::UV0, uvSlot,
            VertexBuffer::AttributeType::FLOAT2, 0, sizeof(float2));
        slot++;
    }

    out.vb = vbBuilder.build(*engine);

    // Upload buffers (MUST be heap memory; filament uploads async)
    uint8_t setSlot = 0;

    auto* posMem = new float3[vcount];
    std::memcpy(posMem, positions.data(), vcount * sizeof(float3));
    out.vb->setBufferAt(*engine, setSlot++,
        VertexBuffer::BufferDescriptor(posMem, vcount * sizeof(float3),
            [](void* p, size_t, void*) { delete[] (float3*)p; }, nullptr));

    if (emitTan) {
        auto* tanMem = new float4[vcount];
        std::memcpy(tanMem, packedTangents.data(), vcount * sizeof(float4));
        out.vb->setBufferAt(*engine, setSlot++,
            VertexBuffer::BufferDescriptor(tanMem, vcount * sizeof(float4),
                [](void* p, size_t, void*) { delete[] (float4*)p; }, nullptr));
    }

    if (emitUV) {
        auto* uvMem = new float2[vcount];
        std::memcpy(uvMem, uvs.data(), vcount * sizeof(float2));
        out.vb->setBufferAt(*engine, setSlot++,
            VertexBuffer::BufferDescriptor(uvMem, vcount * sizeof(float2),
                [](void* p, size_t, void*) { delete[] (float2*)p; }, nullptr));
    }

    // ----------------------------
    // 6) Create IndexBuffer
    // ----------------------------
    out.ib = IndexBuffer::Builder()
        .indexCount(icount)
        .bufferType(IndexBuffer::IndexType::UINT)
        .build(*engine);

    auto* idxMem = new uint32_t[icount];
    std::memcpy(idxMem, indices.data(), icount * sizeof(uint32_t));
    out.ib->setBuffer(*engine,
        IndexBuffer::BufferDescriptor(idxMem, icount * sizeof(uint32_t),
            [](void* p, size_t, void*) { delete[] (uint32_t*)p; }, nullptr));

    // Your computeAabb(mesh) function
    out.aabb = computeAabb(mesh);

    // Final debug
    printf("MeshBuffers: v=%u i=%u uv=%d tan=%d\n",
        vcount, icount, (int)emitUV, (int)emitTan);

    return out;
}
// --------------- recursive node processing ---------------
static void processNodes(
    const aiScene* scene,
    aiNode* node,
    utils::Entity parent,
    filament::Engine* engine,
    std::shared_ptr<RuntimeContext> ctx,
    filament::MaterialInstance* sharedTemplateMI,   // used ONLY as "template": we create per-mesh instances from its Material
    std::shared_ptr<FilaAsset> asset
) {
    using namespace filament;
    using namespace utils;

    auto& em  = EntityManager::get();
    auto& tcm = engine->getTransformManager();

    // 1) Create entity for node
    Entity current = em.create();
    asset->entities.push_back(current);

    // 2) Name registration + map
    std::string nodeName = node->mName.C_Str();
    if (ctx->mNameManager && !nodeName.empty()) {
        ctx->mNameManager->addComponent(current);
        auto ni = ctx->mNameManager->getInstance(current);
        ctx->mNameManager->setName(ni, nodeName.c_str());
    }
    if (!nodeName.empty()) {
        ctx->fbxNodes[nodeName] = current;
    }

    // 3) Transform relative to parent
    auto parentInst = tcm.getInstance(parent);
    tcm.create(current, parentInst, toFilament(node->mTransformation));

    // 4) If node has meshes, build renderable with N primitives
    if (node->mNumMeshes > 0) {
        const uint8_t primCount = (uint8_t)node->mNumMeshes;
        RenderableManager::Builder rb(primCount);

        filament::Aabb mergedAabb{};
        bool haveAabb = false;

        // We’ll create per-primitive MI so each mesh can have its own texture
        for (uint8_t pi = 0; pi < primCount; pi++) {
            const unsigned meshIndex = node->mMeshes[pi];
            aiMesh* mesh = scene->mMeshes[meshIndex];
            if (!mesh) continue;

            printf("Mesh %u UV channels:", meshIndex);
            for (unsigned c = 0; c < AI_MAX_NUMBER_OF_TEXTURECOORDS; c++) {
                if (mesh->HasTextureCoords(c)) printf(" %u", c);
            }
            printf("\n");

            // Build geometry buffers (MUST provide POSITION+TANGENTS+UV0 and must use heap-copied BufferDescriptors)
            MeshBuffers mb = buildMeshBuffers(engine, mesh);
            asset->vbs.push_back(mb.vb);
            asset->ibs.push_back(mb.ib);

            rb.geometry(pi, RenderableManager::PrimitiveType::TRIANGLES,
                        mb.vb, mb.ib, 0, mb.indexCount);

            // Per-mesh MI
            const filament::Material* mat = sharedTemplateMI->getMaterial();
            filament::MaterialInstance* inst = mat->createInstance();

            // Default params (safe)
            inst->setParameter("baseColorFactor", filament::math::float4{1, 1, 1, 1});
            // inst->setParameter("roughness", 0.6f);
            // inst->setParameter("metallic",  0.0f);

            // Try to bind baseColorMap from Assimp material (embedded)
            if (scene->mNumMaterials > mesh->mMaterialIndex) {
                aiMaterial* aimat = scene->mMaterials[mesh->mMaterialIndex];
                aiString texPath;
                bool foundTex = false;

                // PBR baseColor first, fallback to legacy diffuse
                if (aimat && aimat->GetTexture(aiTextureType_BASE_COLOR, 0, &texPath) == AI_SUCCESS) {
                    foundTex = true;
                } else if (aimat && aimat->GetTexture(aiTextureType_DIFFUSE, 0, &texPath) == AI_SUCCESS) {
                    foundTex = true;
                }

                if (foundTex) {
                    const aiTexture* atex = resolveAnyTexture(scene, texPath);
                    if (atex) {
                        filament::Texture* ftex = loadEmbeddedTexture2D(engine, atex, /*srgb=*/true);
                        if (ftex) {
                            filament::TextureSampler sampler(
                                filament::TextureSampler::MinFilter::LINEAR,
                                filament::TextureSampler::MagFilter::LINEAR
                            );
                            inst->setParameter("baseColorMap", ftex, sampler);

                            // Track for cleanup
                            asset->textures.push_back(ftex);
                        }
                    } else {
                        // External path or unsupported reference
                        printf("INFO: Non-embedded texture reference: %s\n", texPath.C_Str());
                    }
                }
            }

            // Attach MI
            rb.material(pi, inst);
            asset->materialInstances.push_back(inst);

            // Merge AABB (simple: take first; better merging can be added)
            if (!haveAabb) { mergedAabb = mb.aabb; haveAabb = true; }
        }

        // Bounding box (important for culling)
        if (haveAabb) {
            rb.boundingBox({ mergedAabb.center(), mergedAabb.extent() });
        } else {
            rb.boundingBox({ {0,0,0}, {1,1,1} });
        }

        rb.build(*engine, current);
    }

    // 5) Recurse
    for (unsigned i = 0; i < node->mNumChildren; i++) {
        processNodes(scene, node->mChildren[i], current, engine, ctx, sharedTemplateMI, asset);
    }
}

// --------------- main entry ---------------

inline std::shared_ptr<FilaAsset> setup_fbx_asset(
    const std::string& path,
    std::shared_ptr<RuntimeContext> ctx,
    filament::Engine* engine,
    filament::MaterialInstance* materialInstance
) {
    printf("=== Starting FBX Loader ===\n");
    printf("Path: %s\n", path.c_str());

    if (!ctx->mNameManager) {
        ctx->mNameManager = new utils::NameComponentManager(utils::EntityManager::get());
    }
    ctx->fbxNodes.clear();

    Assimp::Importer importer;
    const aiScene* scene = importer.ReadFile(
        path,
        aiProcess_Triangulate |
        aiProcess_JoinIdenticalVertices |
        aiProcess_GenSmoothNormals |      // Ensure we have normals
        aiProcess_CalcTangentSpace |      // Required for "lit" shaders
        aiProcess_PopulateArmatureData    // Useful for future skinning
    );

    if (!scene || !scene->mRootNode) {
        printf("Assimp Error: %s\n", importer.GetErrorString());
        return nullptr;
    }

    printf("Assimp: meshes=%u materials=%u\n", scene->mNumMeshes, scene->mNumMaterials);

    if (!materialInstance) {
        printf("ERROR: materialInstance is null\n");
        return nullptr;
    }
    printf("scene->mNumTextures = %u\n", scene->mNumTextures);
    for (unsigned i = 0; i < scene->mNumTextures; i++) {
        const aiTexture* t = scene->mTextures[i];
        printf("  embedded[%u]: filename='%s' w=%u h=%u\n",
            i, t->mFilename.C_Str(), t->mWidth, t->mHeight);
    }
    
    auto asset = std::make_shared<FilaAsset>(engine);

    // Root entity for whole FBX
    utils::Entity sceneRoot = utils::EntityManager::get().create();
    engine->getTransformManager().create(sceneRoot);
    asset->nativeRoot = sceneRoot;
    asset->entities.push_back(sceneRoot);

    processNodes(scene, scene->mRootNode, sceneRoot, engine, ctx, materialInstance, asset);

    printf("FBX nodes mapped: %zu\n", ctx->fbxNodes.size());
    printf("FBX entities created: %zu\n", asset->entities.size());
    printf("=== FBX Loader Finished ===\n");
    return asset;
}

#endif // FBX_ASSET_LOADER_HPP