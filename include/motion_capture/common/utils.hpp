#pragma once
#include <memory>
#include <context/RuntimeContext.hpp>
#include <math/quat.h>
#include <math/mat4.h>
#include <filament/TransformManager.h>

void list_all_bones(RuntimeContext* ctx);

/**
 * Rotates a specific bone by name.
 * @param ctx The RuntimeContext containing our fbxNodes map (populated during load).
 * @param engine The Filament engine.
 * @param boneName The string name of the bone (e.g., "neck", "leftUpperArm").
 * @param localRotation A quaternion representing the new LOCAL rotation.
 */
void rotate_bone(std::shared_ptr<RuntimeContext> ctx, filament::Engine* engine, 
                 const std::string& boneName, const filament::math::quatf& localRotation);