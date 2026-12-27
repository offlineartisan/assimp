# Target Sheet: `assimp/assimp` (`GenBoundingBoxesProcess::checkMesh`)

## Integration & Policy Rules
- **Repository:** `https://github.com/assimp/assimp`
- **PR Base Branch:** `master`
- **Root License:** `BSD-3-Clause` (exception for `./test/models-nonbsd` test assets only)
- **Target File Licenses:**
  - `code/PostProcessing/GenBoundingBoxesProcess.cpp`: `BSD-3-Clause`
  - `code/PostProcessing/GenBoundingBoxesProcess.h`: `BSD-3-Clause`
  - `test/unit/utGenBoundingBoxesProcess.cpp`: `BSD-3-Clause`
- **Copyleft check:** Permissive (`BSD-3-Clause`). Publishing `rattle-opt` on our fork is allowed (`--push-rattle-opt`).
- **AI Policy (`AIToolPolicy.md`):** Explicitly permits AI tools with human-in-the-loop review and transparent labelling (`Assisted-by:` trailer in commit message and disclosure in PR description). Forbids AI use only for `good first issue`-labelled GitHub issues (this is not one).
- **Agent Guidelines (`AGENTS.md`):** Explicitly welcomes AI agents; minimum C++17; use `clang-format` (`.clang-format`, LLVM-based, 4 spaces, `ColumnLimit: 0`).
- **CLA / DCO:** No CLA required. Use `git commit -s` (clean sign-off).
- **Open Overlapping PRs:** Searched `gh pr list --repo assimp/assimp --search "GenBoundingBoxes" --state all --limit 10` — only merged PR #6756 ("GenBoundingBoxes: fix AABB for meshes with coordinates beyond +/-999999"). Top 20 open PRs do not touch `GenBoundingBoxesProcess.{cpp,h}`.

## Target Function & Callers
- **File:** `code/PostProcessing/GenBoundingBoxesProcess.cpp:57-86`
- **Symbol:** `void checkMesh(aiMesh* mesh, aiVector3D& min, aiVector3D& max)` (in namespace `Assimp`, not exported in public header)
- **Shipped callers:** `GenBoundingBoxesProcess::Execute(aiScene* pScene)` -> `checkMesh(mesh, min, max)` (reached whenever `aiProcess_GenBoundingBoxes` is passed to `Importer::ReadFile` / `ApplyPostProcessing`).
- **Existing tests:** `test/unit/utGenBoundingBoxesProcess.cpp` (`executeTest`, `ExecuteFarFromOriginTest`, `ExecuteEmptyMeshTest`).

## Build Configuration & Tooling
- **Compiler (local):** `g++ 16.2.1` (default Release: `-O3 -fvisibility=hidden -fno-strict-aliasing -Wall -Werror -DNDEBUG`), `clang++ 23.1.5`
- **Zlib note:** System `minizip` 1.4 (`minizip-ng`) lacks `unzip.h`, so pass `-DASSIMP_BUILD_ZLIB=ON` (which also enables vendored `ASSIMP_BUILD_MINIZIP=1`).
- **Key options:**
  - `BUILD_SHARED_LIBS`: default `ON` on Linux
  - `ASSIMP_DOUBLE_PRECISION`: default `OFF` (`ai_real` = `float`), alternate `ON` (`ai_real` = `double`)
  - `ASSIMP_WARNINGS_AS_ERRORS`: default `ON` (`-Wall -Werror`)
  - `ASSIMP_ASAN=ON` / `ASSIMP_UBSAN=ON`: CI sanitizer configurations (`.github/workflows/sanitizer.yml`)
- **FP contraction:** Default GCC x86-64 baseline (SSE2, no `-mavx2`/`-march=native`). Comparisons and min/max do not fuse multiply-adds.

## Numerical Contract (`Regime B`)
- Exact IEEE-754 comparison order per axis:
  - `min.c = (pos.c < min.c) ? pos.c : min.c` (`robust_min_spec pos.c min.c`)
  - `max.c = (pos.c > max.c) ? pos.c : max.c` (`robust_max_spec pos.c max.c`)
- **NaN:** If `pos.c` is NaN, `pos.c < min.c` and `pos.c > max.c` are both false -> accumulator preserved unchanged. If initial `min.c`/`max.c` is NaN, preserved unchanged.
- **Signed zero:** If `acc = +0.0` and `pos = -0.0`, `pos < acc` is false -> `+0.0` preserved (first seen wins). If `acc = -0.0` and `pos = +0.0`, `-0.0` preserved.
- **Empty mesh (`mNumVertices == 0`):** `min` and `max` left untouched (`Execute` skips empty meshes).
- **Safe memory bounds:** Never read past `mVertices + mNumVertices` (e.g., avoid over-reading 16 bytes on the final 12-byte `aiVector3f`).

## Baseline Assembly Observation
Both GCC 16.2.1 and Clang 23.1.5 at `-O3 -fno-strict-aliasing`:
- Reload `mesh->mVertices`, `mesh->mNumVertices`, `min.{x,y,z}`, and `max.{x,y,z}` from memory on **every** vertex iteration (potential aliasing between `aiVector3D& min/max` and `mesh->mVertices` / `mesh`).
- Emit 6 conditional branches (`comiss`/`ucomiss` + `jbe` + store) per vertex, with zero SIMD and zero register promotion.

## Verification Coverage
- Native x86-64 Linux (`AMD Ryzen 9 7900X3D`, 12 cores):
  - Default Release (`float`, `ASSIMP_DOUBLE_PRECISION=OFF`) + full `unit` suite
  - Double-precision Release (`double`, `ASSIMP_DOUBLE_PRECISION=ON`) + full `unit` suite
  - Debug ASan (`-DASSIMP_ASAN=ON`) + Debug UBSan (`-DASSIMP_UBSAN=ON`)
  - `-fstack-usage` check on `GenBoundingBoxesProcess.cpp`
  - `clang-format` check on modified files
  - Native planted-bug checks + Rattle planted-bug check
  - Pinned CPU-0 (`taskset -c 0`) interleaved benchmark (>= 20 rounds after warmup)
  - Not tested on real ARM64 / Windows MSVC hardware (noted in PR body).
