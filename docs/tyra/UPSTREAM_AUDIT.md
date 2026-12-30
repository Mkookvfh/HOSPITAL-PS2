# Tyra upstream/toolchain audit — Phase 1.2

Audit date: 2026-12-30
Target repository: https://github.com/h4570/tyra
Selected reference for initial investigation: `v2.7.3`

## Findings

### 1. Repository and release

- GitHub repository metadata identifies the project as a public PlayStation 2 game engine written primarily in C++.
- The repository metadata reports the license as Apache License 2.0.
- The releases endpoint currently returns `v2.7.3` as the newest listed release in the returned release list; it was published on 2024-02-12.
- The release contains `assets.zip` and `ps2dev-intellisense.zip`. These are not required to vendor Tyra source into HOSPITAL-PS2.
- The default branch has newer activity than the listed release. Do not assume the moving `master` branch and `v2.7.3` are equivalent.

### 2. License status — BLOCKER before vendoring

There is a material inconsistency:

- GitHub repository metadata reports `Apache-2.0`.
- The README license section says Apache License 2.0.
- The README badge says MIT.
- A root `LICENSE` file could not be retrieved at the inspected `master` or `v2.7.3` references.

The sample source header in `tutorials/01-hello/src/main.cpp` says Apache License 2.0, but that alone does not resolve the repository-wide discrepancy.

**Decision:** do not copy/vendor Tyra source into HOSPITAL-PS2 and do not redistribute a bundled Tyra archive until the upstream license file/terms are confirmed. An external checkout used only for a local/CI experiment is still subject to the applicable license terms; this note is not legal advice.

### 3. Build system and sample

The official Hello tutorial is a C++ sample:

- `tutorials/01-hello/Makefile` sets `SRCEXT := cpp`.
- It links `-ltyra` and includes `engine/inc` through `tutorials/Makefile.tutorials-base`.
- `tutorials/01-hello/src/main.cpp` constructs `Tyra::Engine`, creates a tutorial game object, and calls `engine.run(&game)`.
- The common `Makefile.base` links PS2SDK libraries including packet2, graph, draw, math3d, png, debug, pad, and audio.

This gives us an official sample structure to follow. It does **not** yet prove that the sample builds in our GitHub Actions environment.

### 4. Container/toolchain reproducibility — BLOCKER before CI integration

The upstream `docker-compose.yml` refers to image `h4570/tyra` without an explicit tag or digest.

The upstream `Dockerfile`:
- starts from `ubuntu:20.04` without an immutable image digest;
- clones `https://github.com/ps2dev/ps2dev.git` without checking out a fixed commit/tag;
- clones `https://github.com/glampert/vclpp.git` without pinning a revision;
- downloads VCL from the moving `master` path.

Therefore, rebuilding this Dockerfile later may produce a different toolchain. The current upstream instructions are useful as a reference, but are not yet a reproducible CI dependency.

### 5. Phase 1 implementation decision

Do not add a Tyra build job yet. First perform an isolated toolchain proof using an exact Tyra ref and record:

1. Tyra ref and resolved commit SHA;
2. Docker image tag and digest, if using a published image;
3. PS2DEV and VCLPP revisions actually present in that image;
4. compiler version output;
5. exact sample build command;
6. resulting ELF path and SHA-256.

If the upstream image cannot be identified reproducibly, create a separately pinned experimental toolchain image in a later commit only after confirming licensing and build prerequisites.

## Isolation rules retained

- Keep all experimental work on `experiment/tyra-phase1`.
- Do not modify `src/`, the production Makefile, or the existing HOSPITAL workflow.
- Do not link HOSPITAL gameplay modules into the Tyra smoke sample.
- Keep the output separate as `TYRA_SMOKE.ELF`.
- Do not submit Tyra and gsKit rendering commands in the same frame.
- Do not merge this experiment into `develop` or `main` during Phase 1.

## Upstream references

- Repository: https://github.com/h4570/tyra
- Release: https://github.com/h4570/tyra/releases/tag/v2.7.3
- Hello sample Makefile: https://github.com/h4570/tyra/blob/v2.7.3/tutorials/01-hello/Makefile
- Hello sample entry point: https://github.com/h4570/tyra/blob/v2.7.3/tutorials/01-hello/src/main.cpp
- Common tutorial Makefile: https://github.com/h4570/tyra/blob/v2.7.3/tutorials/Makefile.tutorials-base
- Dockerfile: https://github.com/h4570/tyra/blob/v2.7.3/Dockerfile
- Docker Compose: https://github.com/h4570/tyra/blob/v2.7.3/docker-compose.yml
