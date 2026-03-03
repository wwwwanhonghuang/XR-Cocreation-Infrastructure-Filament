#ifndef FILA_MESH_HPP
#define FILA_MESH_HPP

#include "FilaObject.hpp"

// --- X11 Conflict Fix Start ---
#ifdef Success
#undef Success
#endif
#include <filament/RenderableManager.h>
// --- X11 Conflict Fix End ---

#include <filament/Box.h>
#include <vector>

class FilaMesh : public FilaObject {
public:
    using FilaObject::FilaObject; // Ensure constructor is inherited

    // We initialize the builder with the total count of parts
    filament::RenderableManager::Builder prepare(size_t primitiveCount) {
        mPrimitiveCount = primitiveCount;
        return filament::RenderableManager::Builder(mPrimitiveCount);
    }

    void addPrimitive(size_t index, 
                      filament::VertexBuffer* vb, 
                      filament::IndexBuffer* ib, 
                      filament::MaterialInstance* mi) {
        if (index >= mVertexBuffers.size()) {
            mVertexBuffers.resize(index + 1);
            mIndexBuffers.resize(index + 1);
            mMaterials.resize(index + 1);
        }
        mVertexBuffers[index] = vb;
        mIndexBuffers[index] = ib;
        mMaterials[index] = mi;
    }

    ~FilaMesh() override {
        // Safe destruction: check for null and use the engine from FilaObject
        for (auto* vb : mVertexBuffers) if (vb) mEngine->destroy(vb);
        for (auto* ib : mIndexBuffers) if (ib) mEngine->destroy(ib);
        for (auto* mi : mMaterials)    if (mi) mEngine->destroy(mi);
    }

private:
    size_t mPrimitiveCount = 1;
    std::vector<filament::VertexBuffer*> mVertexBuffers;
    std::vector<filament::IndexBuffer*> mIndexBuffers;
    std::vector<filament::MaterialInstance*> mMaterials;
};

#endif