#ifndef FILA_OBJECT_HPP
#define FILA_OBJECT_HPP

#include <filament/Engine.h>
#include <filament/TransformManager.h>
#include <utils/Entity.h>
#include <utils/EntityManager.h>

class FilaObject {
public:
    FilaObject(filament::Engine* engine) : mEngine(engine) {
        mEntity = utils::EntityManager::get().create();
    }

    virtual ~FilaObject() {
        // Automatically clean up the entity when the object is deleted
        mEngine->destroy(mEntity);
    }

    void setTransform(const filament::math::mat4f& transform) {
        auto& tm = mEngine->getTransformManager();
        tm.setTransform(tm.getInstance(mEntity), transform);
    }

    utils::Entity getEntity() const { return mEntity; }

protected:
    filament::Engine* mEngine;
    utils::Entity mEntity;
};

#endif