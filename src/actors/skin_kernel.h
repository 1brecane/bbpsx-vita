// actors/skin_kernel.h: the inner loop of the CPU skinning. No Vita / GL dependencies, so it can be tested on a PC.
#ifndef SKIN_KERNEL_H
#define SKIN_KERNEL_H
#include <stdint.h>
#include <stddef.h>
#ifdef __ARM_NEON
#include <arm_neon.h>
#endif

// rest: n * 5 floats (x y z u v); vb: n * 4 bytes (bone0, bone1, weight0, part); pose: 12 floats (3 x 4, row by row) per bone.
// blade: the matrix for vertices of part 1 (the weapon's moving part), which take no weights and no scale; NULL = none.
// Writes x y z of every vertex to out (n * 5 floats); u v are left alone.
static void skin_vertices(float *out, const float *rest, const uint8_t *vb, uint32_t n, const float *pose, const float *blade, float scale) {
#ifdef __ARM_NEON
    for (uint32_t v = 0; v < n; v++, out += 5, rest += 5, vb += 4) {
        int is_blade = blade && vb[3] == 1;
        const float *a = is_blade ? blade : pose + (size_t)vb[0] * 12;
        float32x4_t r0 = vld1q_f32(a), r1 = vld1q_f32(a + 4), r2 = vld1q_f32(a + 8);
        if (!is_blade && vb[2] != 255) {      // two bones: blend the matrices first, then transform once
            const float *b = pose + (size_t)vb[1] * 12; float w0 = vb[2] * (1.0f / 255.0f), w1 = 1.0f - w0;
            r0 = vmlaq_n_f32(vmulq_n_f32(r0, w0), vld1q_f32(b), w1);
            r1 = vmlaq_n_f32(vmulq_n_f32(r1, w0), vld1q_f32(b + 4), w1);
            r2 = vmlaq_n_f32(vmulq_n_f32(r2, w0), vld1q_f32(b + 8), w1);
        }
        float32x4_t p = vsetq_lane_f32(1.0f, vld1q_f32(rest), 3);
        r0 = vmulq_f32(r0, p); r1 = vmulq_f32(r1, p); r2 = vmulq_f32(r2, p);
        float32x2_t x = vadd_f32(vget_low_f32(r0), vget_high_f32(r0)), y = vadd_f32(vget_low_f32(r1), vget_high_f32(r1)), z = vadd_f32(vget_low_f32(r2), vget_high_f32(r2));
        float32x2_t xy = vpadd_f32(x, y), zz = vpadd_f32(z, z);
        if (!is_blade) { xy = vmul_n_f32(xy, scale); zz = vmul_n_f32(zz, scale); }
        vst1_f32(out, xy); vst1_lane_f32(out + 2, zz, 0);
    }
#else
    for (uint32_t v = 0; v < n; v++, out += 5, rest += 5, vb += 4) {
        float x = rest[0], y = rest[1], z = rest[2];
        if (blade && vb[3] == 1) { for (int r = 0; r < 3; r++) out[r] = blade[r*4]*x + blade[r*4+1]*y + blade[r*4+2]*z + blade[r*4+3]; continue; }
        const float *a = pose + (size_t)vb[0] * 12, *b = pose + (size_t)vb[1] * 12; float w0 = vb[2] * (1.0f / 255.0f), w1 = 1.0f - w0;
        for (int r = 0; r < 3; r++) out[r] = (w0 * (a[r*4]*x + a[r*4+1]*y + a[r*4+2]*z + a[r*4+3]) + w1 * (b[r*4]*x + b[r*4+1]*y + b[r*4+2]*z + b[r*4+3])) * scale;
    }
#endif
}
#endif
