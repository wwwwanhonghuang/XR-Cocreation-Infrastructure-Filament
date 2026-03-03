#pragma once
#include <math/quat.h>
#include <math/mat4.h>
#include <cmath>
#include <motion_capture/geometry.hpp>

static inline filament::math::float3 translation_from_transform(
    const filament::math::mat4f& M
);
static inline filament::math::quatf quat_from_world_transform(
    const filament::math::mat4f& M
) ;


static inline filament::math::quatf quat_from_local_transform(const filament::math::mat4f& M) {
    // same math you already used in quat_from_world_transform, but feeding local matrix is fine too
    return quat_from_world_transform(M);
}


static inline filament::math::float3 to_f3(const KP2& p, float z = 0.0f) {
    return { p.x, -p.y, z };
}

static inline filament::math::float3 translation_from_transform(
    const filament::math::mat4f& M
) {
    return M[3].xyz;
}

static inline filament::math::quatf quat_fromTo(
    const filament::math::float3& fromDir,
    const filament::math::float3& toDir
) {
    using namespace filament::math;

    float3 f = normalize(fromDir);
    float3 t = normalize(toDir);

    float cosTheta = dot(f, t);

    // If directions are almost the same
    if (cosTheta > 0.9999f) {
        return quatf(1.0f, 0.0f, 0.0f, 0.0f); // identity
    }

    // If directions are opposite
    if (cosTheta < -0.9999f) {
        // Find an orthogonal axis to rotate around
        float3 axis = cross(float3(1, 0, 0), f);
        if (length(axis) < 1e-4f) {
            axis = cross(float3(0, 1, 0), f);
        }
        axis = normalize(axis);
        // 180 deg rotation: w = 0, vector = axis
        return quatf(0.0f, axis.x, axis.y, axis.z);
    }

    float3 axis = cross(f, t);
    float s = sqrtf((1.0f + cosTheta) * 2.0f);
    float invS = 1.0f / s;

    // quaternion = [w, xyz]
    float w = 0.5f * s;
    float x = axis.x * invS;
    float y = axis.y * invS;
    float z = axis.z * invS;

    return quatf(w, x, y, z);
}

static inline filament::math::float3 to_f3_mirrorX(
    const KP2& p,
    int frameWidth,
    float z = 0.0f
) {
    float mx = (float)frameWidth - p.x;   // mirror horizontally
    return { mx, -p.y, z };
}



static inline  filament::math::float3 rotate_vec(const filament::math::quatf& q, const filament::math::float3& v) {
    using namespace filament::math;
    // q * (0,v) * conj(q)
    quatf p(0.0f, v.x, v.y, v.z);
    quatf qc(q.w, -q.x, -q.y, -q.z);
    quatf r = q * p * qc;
    return float3(r.x, r.y, r.z);
}


static inline filament::math::quatf quat_from_world_transform(
    const filament::math::mat4f& M
) {
    using namespace filament::math;

    float m00 = M[0][0], m01 = M[1][0], m02 = M[2][0];
    float m10 = M[0][1], m11 = M[1][1], m12 = M[2][1];
    float m20 = M[0][2], m21 = M[1][2], m22 = M[2][2];

    float trace = m00 + m11 + m22;
    float w, x, y, z;

    if (trace > 0.0f) {
        float s = sqrtf(trace + 1.0f) * 2.0f;
        w = 0.25f * s;
        x = (m21 - m12) / s;
        y = (m02 - m20) / s;
        z = (m10 - m01) / s;
    } else if ((m00 > m11) && (m00 > m22)) {
        float s = sqrtf(1.0f + m00 - m11 - m22) * 2.0f;
        w = (m21 - m12) / s;
        x = 0.25f * s;
        y = (m01 + m10) / s;
        z = (m02 + m20) / s;
    } else if (m11 > m22) {
        float s = sqrtf(1.0f + m11 - m00 - m22) * 2.0f;
        w = (m02 - m20) / s;
        x = (m01 + m10) / s;
        y = 0.25f * s;
        z = (m12 + m21) / s;
    } else {
        float s = sqrtf(1.0f + m22 - m00 - m11) * 2.0f;
        w = (m10 - m01) / s;
        x = (m02 + m20) / s;
        y = (m12 + m21) / s;
        z = 0.25f * s;
    }

    return quatf(w, x, y, z);
}




static inline filament::math::quatf quat_look_rotation(
    const filament::math::float3& forward,
    const filament::math::float3& worldUp
) {
    using namespace filament::math;

    float3 f = normalize(forward);
    float3 r = normalize(cross(worldUp, f));
    float3 u = cross(f, r);

    // Build rotation matrix components manually
    float m00 = r.x, m01 = u.x, m02 = f.x;
    float m10 = r.y, m11 = u.y, m12 = f.y;
    float m20 = r.z, m21 = u.z, m22 = f.z;

    float trace = m00 + m11 + m22;
    float w, x, y, z;

    if (trace > 0.0f) {
        float s = sqrtf(trace + 1.0f) * 2.0f;
        w = 0.25f * s;
        x = (m21 - m12) / s;
        y = (m02 - m20) / s;
        z = (m10 - m01) / s;
    } else if ((m00 > m11) && (m00 > m22)) {
        float s = sqrtf(1.0f + m00 - m11 - m22) * 2.0f;
        w = (m21 - m12) / s;
        x = 0.25f * s;
        y = (m01 + m10) / s;
        z = (m02 + m20) / s;
    } else if (m11 > m22) {
        float s = sqrtf(1.0f + m11 - m00 - m22) * 2.0f;
        w = (m02 - m20) / s;
        x = (m01 + m10) / s;
        y = 0.25f * s;
        z = (m12 + m21) / s;
    } else {
        float s = sqrtf(1.0f + m22 - m00 - m11) * 2.0f;
        w = (m10 - m01) / s;
        x = (m02 + m20) / s;
        y = (m12 + m21) / s;
        z = 0.25f * s;
    }

    return quatf(w, x, y, z);
}

