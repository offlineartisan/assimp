// SPDX-License-Identifier: BSD-3-Clause
#ifndef ASSIMP_RATTLE_H
#define ASSIMP_RATTLE_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

// Precondition: verts_len >= 3 * n, min_len >= 3, max_len >= 3,
// all pointers non-NULL and non-aliasing.
void assimp_rattle_aabb_f32_base(
    const float *verts_ptr, size_t verts_len,
    size_t n,
    float *min_ptr, size_t min_len,
    float *max_ptr, size_t max_len);

void assimp_rattle_aabb_f32_sse_opt(
    const float *verts_ptr, size_t verts_len,
    size_t n,
    float *min_ptr, size_t min_len,
    float *max_ptr, size_t max_len);

void assimp_rattle_aabb_f32_opt(
    const float *verts_ptr, size_t verts_len,
    size_t n,
    float *min_ptr, size_t min_len,
    float *max_ptr, size_t max_len);

void assimp_rattle_aabb_f64_base(
    const double *verts_ptr, size_t verts_len,
    size_t n,
    double *min_ptr, size_t min_len,
    double *max_ptr, size_t max_len);

void assimp_rattle_aabb_f64_opt(
    const double *verts_ptr, size_t verts_len,
    size_t n,
    double *min_ptr, size_t min_len,
    double *max_ptr, size_t max_len);

#ifdef __cplusplus
}
#endif

#endif // ASSIMP_RATTLE_H
