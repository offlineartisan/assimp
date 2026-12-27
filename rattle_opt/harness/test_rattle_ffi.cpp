// SPDX-License-Identifier: BSD-3-Clause
#include "assimp_rattle.h"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <random>
#include <vector>

static uint32_t fbits(float x) {
    uint32_t u = 0;
    std::memcpy(&u, &x, sizeof(u));
    return u;
}

static uint64_t dbits(double x) {
    uint64_t u = 0;
    std::memcpy(&u, &x, sizeof(u));
    return u;
}

template <typename T>
static void ref_check(const T *verts, size_t n, T mn[3], T mx[3]) {
    for (size_t i = 0; i < n; ++i) {
        const T px = verts[3 * i + 0];
        const T py = verts[3 * i + 1];
        const T pz = verts[3 * i + 2];
        if (px < mn[0]) mn[0] = px;
        if (py < mn[1]) mn[1] = py;
        if (pz < mn[2]) mn[2] = pz;
        if (px > mx[0]) mx[0] = px;
        if (py > mx[1]) mx[1] = py;
        if (pz > mx[2]) mx[2] = pz;
    }
}

static int failures = 0;

static void check_f32_eq(const char *label, const float a[3], const float b[3]) {
    for (int k = 0; k < 3; ++k) {
        if (fbits(a[k]) != fbits(b[k])) {
            if (std::isnan(a[k]) && std::isnan(b[k])) {
                continue;
            }
            std::fprintf(stderr, "FAIL [%s] axis %d: got 0x%08x (%g) vs ref 0x%08x (%g)\n",
                         label, k, fbits(a[k]), a[k], fbits(b[k]), b[k]);
            ++failures;
        }
    }
}

static void check_f64_eq(const char *label, const double a[3], const double b[3]) {
    for (int k = 0; k < 3; ++k) {
        if (dbits(a[k]) != dbits(b[k])) {
            if (std::isnan(a[k]) && std::isnan(b[k])) {
                continue;
            }
            std::fprintf(stderr, "FAIL [%s] axis %d: got 0x%016llx (%g) vs ref 0x%016llx (%g)\n",
                         label, k, (unsigned long long)dbits(a[k]), a[k],
                         (unsigned long long)dbits(b[k]), b[k]);
            ++failures;
        }
    }
}

static void run_case_f32(const char *label, const std::vector<float> &v, size_t n,
                         const float mn0[3], const float mx0[3]) {
    float rmn[3] = {mn0[0], mn0[1], mn0[2]};
    float rmx[3] = {mx0[0], mx0[1], mx0[2]};
    float bmn[3] = {mn0[0], mn0[1], mn0[2]};
    float bmx[3] = {mx0[0], mx0[1], mx0[2]};
    float smn[3] = {mn0[0], mn0[1], mn0[2]};
    float smx[3] = {mx0[0], mx0[1], mx0[2]};
    float omn[3] = {mn0[0], mn0[1], mn0[2]};
    float omx[3] = {mx0[0], mx0[1], mx0[2]};
    const float *ptr = v.empty() ? nullptr : v.data();
    static const float dummy = 0.0f;
    const float *safe_ptr = ptr ? ptr : &dummy;
    ref_check(safe_ptr, n, rmn, rmx);
    assimp_rattle_aabb_f32_base(safe_ptr, v.size(), n, bmn, 3, bmx, 3);
    assimp_rattle_aabb_f32_sse_opt(safe_ptr, v.size(), n, smn, 3, smx, 3);
    assimp_rattle_aabb_f32_opt(safe_ptr, v.size(), n, omn, 3, omx, 3);
    check_f32_eq(label, bmn, rmn);
    check_f32_eq(label, bmx, rmx);
    check_f32_eq(label, smn, rmn);
    check_f32_eq(label, smx, rmx);
    check_f32_eq(label, omn, rmn);
    check_f32_eq(label, omx, rmx);
}

static void run_case_f64(const char *label, const std::vector<double> &v, size_t n,
                         const double mn0[3], const double mx0[3]) {
    double rmn[3] = {mn0[0], mn0[1], mn0[2]};
    double rmx[3] = {mx0[0], mx0[1], mx0[2]};
    double bmn[3] = {mn0[0], mn0[1], mn0[2]};
    double bmx[3] = {mx0[0], mx0[1], mx0[2]};
    double omn[3] = {mn0[0], mn0[1], mn0[2]};
    double omx[3] = {mx0[0], mx0[1], mx0[2]};
    static const double dummy = 0.0;
    const double *safe_ptr = v.empty() ? &dummy : v.data();
    ref_check(safe_ptr, n, rmn, rmx);
    assimp_rattle_aabb_f64_base(safe_ptr, v.size(), n, bmn, 3, bmx, 3);
    assimp_rattle_aabb_f64_opt(safe_ptr, v.size(), n, omn, 3, omx, 3);
    check_f64_eq(label, bmn, rmn);
    check_f64_eq(label, bmx, rmx);
    check_f64_eq(label, omn, rmn);
    check_f64_eq(label, omx, rmx);
}

int main() {
    constexpr float kMaxF = std::numeric_limits<float>::max();
    constexpr float kInfF = std::numeric_limits<float>::infinity();
    constexpr float kNanF = std::numeric_limits<float>::quiet_NaN();
    const float initMinF[3] = {kMaxF, kMaxF, kMaxF};
    const float initMaxF[3] = {-kMaxF, -kMaxF, -kMaxF};

    // Empty mesh preserves arbitrary initial bounds
    const float arbMin[3] = {1.5f, -2.5f, 3.5f};
    const float arbMax[3] = {4.5f, 5.5f, -6.5f};
    run_case_f32("empty", {}, 0, arbMin, arbMax);

    // Sizes 1..20 + large random
    std::mt19937 rng(12345);
    std::uniform_real_distribution<float> dist(-1e5f, 1e5f);
    for (size_t n : {1u, 2u, 3u, 4u, 5u, 7u, 8u, 9u, 15u, 16u, 100u, 1025u, 10000u}) {
        std::vector<float> v(3 * n);
        for (float &x : v) x = dist(rng);
        run_case_f32("rand_f32", v, n, initMinF, initMaxF);
    }

    // Signed zero tie-break ordering (both +0.0 before -0.0 and -0.0 before +0.0)
    run_case_f32("signed_zero_pos_first", {+0.0f, -0.0f, +0.0f, -0.0f, +0.0f, -0.0f}, 2, initMinF, initMaxF);
    run_case_f32("signed_zero_neg_first", {-0.0f, +0.0f, -0.0f, +0.0f, -0.0f, +0.0f}, 2, initMinF, initMaxF);

    // NaN in vertices ignored, NaN in initial bounds preserved
    run_case_f32("nan_in_verts", {kNanF, 2.0f, kNanF, -1.0f, kNanF, 5.0f, 3.0f, -4.0f, 0.0f}, 3, initMinF, initMaxF);
    const float nanMin[3] = {kNanF, kMaxF, kMaxF};
    const float nanMax[3] = {-kMaxF, kNanF, -kMaxF};
    run_case_f32("nan_in_init", {1.0f, 2.0f, 3.0f, -1.0f, -2.0f, -3.0f}, 2, nanMin, nanMax);

    // Infinities and far-from-origin
    run_case_f32("inf", {-kInfF, kInfF, 0.0f, kInfF, -kInfF, 1.0f}, 2, initMinF, initMaxF);
    run_case_f32("far", {2600000.0f, -2600000.0f, 2600099.0f, 2600099.0f, -2600099.0f, 2600000.0f}, 2, initMinF, initMaxF);

    // Double precision parity
    constexpr double kMaxD = std::numeric_limits<double>::max();
    constexpr double kNanD = std::numeric_limits<double>::quiet_NaN();
    const double initMinD[3] = {kMaxD, kMaxD, kMaxD};
    const double initMaxD[3] = {-kMaxD, -kMaxD, -kMaxD};
    std::uniform_real_distribution<double> ddist(-1e9, 1e9);
    for (size_t n : {0u, 1u, 3u, 4u, 7u, 100u, 1025u}) {
        std::vector<double> dv(3 * n);
        for (double &x : dv) x = ddist(rng);
        run_case_f64("rand_f64", dv, n, initMinD, initMaxD);
    }
    run_case_f64("nan_f64", {kNanD, 1.0, kNanD, -2.0, kNanD, 3.0}, 2, initMinD, initMaxD);
    run_case_f64("signed_zero_f64", {+0.0, -0.0, +0.0, -0.0, +0.0, -0.0}, 2, initMinD, initMaxD);

    if (failures == 0) {
        std::printf("PASS: all direct C++ FFI parity checks matched bit-for-bit (0 failures)\n");
        return 0;
    }
    std::fprintf(stderr, "FAILED: %d mismatches\n", failures);
    return 1;
}
