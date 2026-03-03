#include <motion_capture/op_kp_avatar_mapping.hpp>


void cache_bone_rest(std::shared_ptr<RuntimeContext> ctx, filament::Engine* engine, const std::string& boneName) {
    auto it = ctx->fbxNodes.find(boneName);
    if (it == ctx->fbxNodes.end()) {
        printf("[rest] bone not found: %s\n", boneName.c_str());
        return;
    }
    auto& tm = engine->getTransformManager();
    auto inst = tm.getInstance(it->second);
    if (!inst) return;

    filament::math::mat4f M = tm.getTransform(inst); // LOCAL transform
    BoneRest br;
    br.t = translation_from_transform(M);
    br.r = quat_from_local_transform(M);
    br.valid = true;

    ctx->boneRest[boneName] = br;
    printf("[rest] cached %s\n", boneName.c_str());
}