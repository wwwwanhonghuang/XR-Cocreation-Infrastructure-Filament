#pragma once
#include <memory>
#include <context/RuntimeContext.hpp>
#include <motion_capture/math.hpp>

void cache_bone_rest(std::shared_ptr<RuntimeContext> ctx, filament::Engine* engine, const std::string& boneName);


static inline KP2 kp_body25(const std::vector<float>& kps, int person, int part) {
    const int K = 25;
    const int base = (person * K + part) * 3;
    if (base + 2 >= (int)kps.size()) return {};
    return { kps[base + 0], kps[base + 1], kps[base + 2] };
}



static inline filament::math::quatf bone_world_rot_from_points(
    const filament::math::float3& A,
    const filament::math::float3& B,
    const filament::math::float3& C
) {
    using namespace filament::math;
    float3 f = B - A;
    if (length(f) < 1e-4f) return quatf(1.0f, 0.0f, 0.0f, 0.0f);

    // For 2D OpenPose: use a stable "up" derived from camera forward
    // cameraForward = (0,0,1). Use it to generate a consistent up.
    float3 cameraForward = float3(0, 0, 1);

    // Use C to choose consistent side (optional but helps with flipping):
    // If elbow plane is "inverted", flip up.
    float3 sideHint = C - B;
    float sign = dot(cross(f, sideHint), cameraForward) >= 0.0f ? 1.0f : -1.0f;

    float3 worldUp = sign * float3(0, 1, 0);

    return quat_look_rotation(f, worldUp);
}


static inline void set_bone_local_rotation_from_rest(
    RuntimeContext* ctx,
    filament::Engine* engine,
    const std::string& boneName,
    const filament::math::quatf& localRot
) {
    auto it = ctx->fbxNodes.find(boneName);
    if (it == ctx->fbxNodes.end()) return;

    auto restIt = ctx->boneRest.find(boneName);
    if (restIt == ctx->boneRest.end() || !restIt->second.valid) return;

    const BoneRest& rest = restIt->second;

    auto& tm = engine->getTransformManager();
    auto inst = tm.getInstance(it->second);
    if (!inst) return;

    filament::math::mat4f M = filament::math::mat4f::translation(rest.t) * filament::math::mat4f(localRot);
    tm.setTransform(inst, M);
}


static bool drive_bone_from_segment_delta(
    RuntimeContext* ctx,
    filament::Engine* engine,
    const std::vector<float>& kps,
    int numPeople,
    int frameWidth,
    int startKp,                 // OpenPose joint index A
    int endKp,                   // OpenPose joint index B
    const std::string& boneName, // avatar bone
    const std::string& parentName,
    const filament::math::float3& bindDirLocal,
    float confThresh = 0.2f,
    float smooth = 0.25f
) {
    using namespace filament::math;
    if (numPeople <= 0) return false;
    const int p = 0;

    KP2 a = kp_body25(kps, p, startKp);
    KP2 b = kp_body25(kps, p, endKp);
    if (a.c < confThresh || b.c < confThresh) return false;

    float3 A = to_f3_mirrorX(a, frameWidth);
    float3 B = to_f3_mirrorX(b, frameWidth);

    float3 dirWorld = B - A;
    if (length(dirWorld) < 1e-4f) return false;
    dirWorld = normalize(dirWorld);

    // parent world rotation
    auto itP = ctx->fbxNodes.find(parentName);
    if (itP == ctx->fbxNodes.end()) return false;

    auto& tm = engine->getTransformManager();
    auto pInst = tm.getInstance(itP->second);
    if (!pInst) return false;

    quatf qParentWorld = quat_from_world_transform(tm.getWorldTransform(pInst));
    quatf qInvParent(qParentWorld.w, -qParentWorld.x, -qParentWorld.y, -qParentWorld.z);

    float3 dirParentLocal = rotate_vec(qInvParent, dirWorld);
    dirParentLocal = normalize(dirParentLocal);

    // rest
    auto restIt = ctx->boneRest.find(boneName);
    if (restIt == ctx->boneRest.end() || !restIt->second.valid) return false;

    // delta
    quatf delta = quat_fromTo(bindDirLocal, dirParentLocal);
    quatf localRot = restIt->second.r * delta;

    // smooth (per-bone)
    static std::unordered_map<std::string, quatf> prev;
    if (!prev.count(boneName)) prev[boneName] = quatf(1,0,0,0);
    localRot = slerp(prev[boneName], localRot, smooth);
    prev[boneName] = localRot;

    set_bone_local_rotation_from_rest(ctx, engine, boneName, localRot);
    return true;
}
static void drive_upper_body(
    RuntimeContext* ctx,
    filament::Engine* engine,
    const std::vector<float>& kps,
    int numPeople,
    int frameWidth
) {
    using namespace filament::math;

    // --- TORSO ---
    // MidHip(8) -> Neck(1)
    // Try bindDirLocal = (0, 1, 0). If upside-down, change to (0, -1, 0).
    drive_bone_from_segment_delta(ctx, engine, kps, numPeople, frameWidth,
        8, 1, "J_Bip_C_Spine", "J_Bip_C_Hips", float3(0, 1, 0), 0.2f, 0.2f);

    drive_bone_from_segment_delta(ctx, engine, kps, numPeople, frameWidth,
        8, 1, "J_Bip_C_Chest", "J_Bip_C_Spine", float3(0, 1, 0), 0.2f, 0.2f);

    // --- NECK / HEAD ---
    // Neck(1) -> Nose(0)
    drive_bone_from_segment_delta(ctx, engine, kps, numPeople, frameWidth,
        1, 0, "J_Bip_C_Neck", "J_Bip_C_Chest", float3(0, 1, 0), 0.2f, 0.25f);

    drive_bone_from_segment_delta(ctx, engine, kps, numPeople, frameWidth,
        1, 0, "J_Bip_C_Head", "J_Bip_C_Neck", float3(0, 1, 0), 0.2f, 0.25f);

    // --- ARMS ---
    // Left upper: LShoulder(5) -> LElbow(6)
    drive_bone_from_segment_delta(ctx, engine, kps, numPeople, frameWidth,
        5, 6, "J_Bip_L_UpperArm", "J_Bip_C_Chest", float3(-1, 0, 0), 0.2f, 0.25f);

    // Left lower: LElbow(6) -> LWrist(7)
    drive_bone_from_segment_delta(ctx, engine, kps, numPeople, frameWidth,
        6, 7, "J_Bip_L_LowerArm", "J_Bip_L_UpperArm", float3(-1, 0, 0), 0.2f, 0.25f);

    // Right upper: RShoulder(2) -> RElbow(3)
    drive_bone_from_segment_delta(ctx, engine, kps, numPeople, frameWidth,
        2, 3, "J_Bip_R_UpperArm", "J_Bip_C_Chest", float3(1, 0, 0), 0.2f, 0.25f);

    // Right lower: RElbow(3) -> RWrist(4)
    drive_bone_from_segment_delta(ctx, engine, kps, numPeople, frameWidth,
        3, 4, "J_Bip_R_LowerArm", "J_Bip_R_UpperArm", float3(1, 0, 0), 0.2f, 0.25f);
}

