# Flow Ledger: `assimp/assimp` (`GenBoundingBoxesProcess::checkMesh`)

## Step 1: Audit & Baseline
- Repo: `assimp/assimp`, base branch `master`, local branch `rattle-opt`.
- License: `BSD-3-Clause` (root + target files; `./test/models-nonbsd` exception for test models only).
- AI policy: `AIToolPolicy.md` permits AI tools with human-in-the-loop and transparent disclosure; `AGENTS.md` explicitly welcomes AI agents.
- Open PRs touching `GenBoundingBoxesProcess`: none (PR #6756 already merged).
- Contract: `Regime B` (`robust_min_spec` / `robust_max_spec` matching `pos < min ? pos : min` and `pos > max ? pos : max`, preserving NaN, signed zero, empty meshes, and initial bounds).
- Baseline build: `~/scratch/assimp/build-base` (`g++ 16.2.1`, Release, `-DASSIMP_BUILD_ZLIB=ON -DASSIMP_BUILD_TESTS=ON -DASSIMP_WARNINGS_AS_ERRORS=ON -DASSIMP_BUILD_ASSIMP_TOOLS=OFF`). Existing `utGenBoundingBoxesProcess.*` (3/3 tests) PASSED.
- Baseline assembly (`g++ 16.2.1 -O3 -fno-strict-aliasing`, `clang++ 23.1.5 -O3 -fno-strict-aliasing`): reloads `mVertices`, `mNumVertices`, `min`, `max` every iteration + 6 conditional branches per vertex.

## Step 2: Rattle Proofs & FFI Bridge
- Reused `@rattle_dsp_proofs//dsp_core`: `robust_min_spec`, `robust_max_spec`, `lane_f32`, `lane_f64`, `neg_neg_float`, `neg_robust_min_neg`, `simd_lt`, `simd_select`, `simd_lt64`, `simd_select64`.
- Proved crates (`#![targets("x86_64-linux")]`, `#![total]`, `proved = True`, **0 axioms**, **0 `unsafe` blocks**):
  - `//base:assimp_base` (`robust_min32/64`, `robust_max32/64`, `aabb_check_mesh_f32_base`, `aabb_check_mesh_f64_base`)
  - `//opt:assimp_opt` (`robust_min_f32x4`, `robust_max_f32x4`, `robust_min_f32x8`, `robust_min_f64x4`, `robust_max_f64x4`, `extend_packed_aabb_f32x8` via `neg_robust_min_neg`, `aabb_check_mesh_f32_sse_opt`, `aabb_check_mesh_f32_opt`, `aabb_check_mesh_f64_opt`)
  - `//:assimp_bridge` -> `//:libassimp_rattle.so`
- `bazel test //base/... //opt/...`: PASSED (2/2 test targets).
- `dup_scan.py --min 2 --extra rattle_opt`: **0** duplicates of `dsp_core`.
- `objdump -d bazel-bin/libassimp_rattle.so`: confirmed `vminps`/`vmaxps`/`vminpd`/`vmaxpd`, only 2 `ud2` (`_overflow`, `_panic`), 0 in hot loops.
- Rattle planted-bug check: swapped `robust_min_f32x8(v, acc)` -> `robust_min_f32x8(acc, v)` in `extend_packed_aabb_f32x8`; `bazel test //opt:assimp_opt_test` REFUSED it in 3.2s (type mismatch on `known.args.v` vs `known.args.acc`). Restored clean code and re-verified PASS.
- Direct C++ FFI parity harness (`harness/test_rattle_ffi.cpp`): PASS (0 mismatches across empty, sizes 1..10000, signed-zero tie-break orderings, NaN in vertices, NaN in initial bounds, infinities, far-from-origin, and f64).

## Step 3: Native C++ Backport & Verification
- Candidate CPU-0 interleaved sweep (25 rounds, `g++ 16.2.1 -O3 -fvisibility=hidden -fno-strict-aliasing`, AMD Ryzen 9 7900X3D):
  - `N=16`: upstream 26.1 ns | sse1v 7.8 ns (3.35x) | sse_s3 7.4 ns (3.51x) | sse_s3_u2 7.3 ns (3.58x) | avx_s3 4.6 ns (5.66x)
  - `N=100`: upstream 168.4 ns | sse1v 36.6 ns (4.60x) | sse_s3 23.1 ns (7.30x) | sse_s3_u2 20.6 ns (8.18x) | avx_s3 11.7 ns (14.35x)
  - `N=1000`: upstream 2180.7 ns | sse1v 422.1 ns (5.17x) | sse_s3 198.6 ns (10.98x) | sse_s3_u2 160.9 ns (13.55x) | avx_s3 53.1 ns (41.05x)
  - `N=10000`: upstream 36701.9 ns | sse1v 4110.9 ns (8.93x) | sse_s3 1906.1 ns (19.25x) | sse_s3_u2 1561.2 ns (23.51x) | avx_s3 779.7 ns (47.07x)
  - `N=100000`: upstream 369141.5 ns | sse1v 42939.5 ns (8.60x) | sse_s3 20606.8 ns (17.91x) | sse_s3_u2 16782.2 ns (22.00x) | avx_s3 9752.9 ns (37.85x)
  - `N=1000000`: upstream 3275425.2 ns | sse1v 819969.8 ns (3.99x) | sse_s3 463814.4 ns (7.06x) | sse_s3_u2 175913.6 ns (18.62x) | avx_s3 98167.0 ns (33.37x)
- Pending full backport verification and PR posting.
