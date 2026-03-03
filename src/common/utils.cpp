#include <motion_capture/common/utils.hpp>

void list_all_bones(RuntimeContext* ctx) {
    printf("\n--- Available Bones in Avatar ---\n");
    size_t count = 0;
    for (auto const& [name, entity] : ctx->fbxNodes) {
        // We use %zu for size_t and %u for entity ID (which is usually a uint32)
        printf("[%zu] Bone Name: %s  (Entity ID: %u)\n", 
               count++, name.c_str(), entity.getId());
    }
    printf("---------------------------------\n\n");
}


/**
 * Rotates a specific bone by name.
 * @param ctx The RuntimeContext containing our fbxNodes map (populated during load).
 * @param engine The Filament engine.
 * @param boneName The string name of the bone (e.g., "neck", "leftUpperArm").
 * @param localRotation A quaternion representing the new LOCAL rotation.
 */
void rotate_bone(std::shared_ptr<RuntimeContext> ctx, filament::Engine* engine, 
                 const std::string& boneName, const filament::math::quatf& localRotation) {
    
    auto it = ctx->fbxNodes.find(boneName);
    if (it == ctx->fbxNodes.end()) return;

    utils::Entity boneEntity = it->second;
    auto& tcm = engine->getTransformManager();
    auto ins = tcm.getInstance(boneEntity);

    if (ins) {
        filament::math::mat4f currentXform = tcm.getTransform(ins);
        filament::math::float3 translation = currentXform[3].xyz;
        
        // Build the new local transform
        filament::math::mat4f newXform = filament::math::mat4f::translation(translation) * filament::math::mat4f(localRotation);
            
        tcm.setTransform(ins, newXform);
    }
}

