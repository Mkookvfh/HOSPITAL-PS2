# HOSPITAL-PS2 — Tyra Hybrid Migration / Phase 1

## Status

Phase 1 is a compatibility and isolation phase. This branch is based on `develop`.
The original C gameplay, save system, PS2SDK/gsKit renderer, and existing build
workflow remain the reference implementation.

**No existing source file is modified in Phase 1.** This document is the first,
documentation-only commit on the experimental branch.

## Goals

1. Preserve the known-good HOSPITAL-PS2 implementation as the baseline.
2. Verify the Tyra toolchain and its current build instructions independently.
3. Produce a minimal Tyra-only PS2 test ELF in an isolated target.
4. Measure whether a future renderer adapter is feasible before integrating it.
5. Keep the current gsKit build and regression tests unchanged.

## Non-goals

- Do not port gameplay, patient/staff simulation, economy, events, queues, or save
  data to C++.
- Do not replace `src/main.c`, `src/render3d.c`, `src/gfx.c`, or the Makefile.
- Do not submit Tyra and gsKit rendering commands in the same frame.
- Do not merge experimental renderer code into `develop` or `main` during Phase 1.

## Existing baseline (develop)

- Language: C99 gameplay and platform code.
- Build: PS2SDK + gsKit; output `HOSPITAL.ELF`.
- Entry point and frame loop: `src/main.c`.
- Renderer interface: `src/render3d.c` and related headers.
- Existing host regression tests: `make test`.
- Existing GitHub Actions workflow: `.github/workflows/build.yml`.

The current renderer owns gsKit's GS/DMA submission and frame synchronization.
Tyra has its own PS2 rendering/toolchain abstractions. A future bridge must
therefore define explicit ownership of GS, DMA, VU resources, frame submission,
and synchronization. A C/C++ ABI boundary alone does not make two renderers safe
to run together.

## Phase 1 work packages

### P1.1 — Baseline and branch isolation

- Base branch: `develop`.
- Experiment branch: `experiment/tyra-phase1`.
- Keep all current source files and the original build workflow untouched.
- Run the existing `make test` and PS2 release build in CI as the baseline.

### P1.2 — Tyra toolchain verification

- Read the official Tyra README, supported compiler/toolchain version, examples,
  and license.
- Pin a known Tyra revision or release; do not build against an unpinned moving
  branch in a reproducible workflow.
- Confirm that the official Docker/toolchain image can build a minimal sample.
- Record exact image tag, Tyra revision, compiler version, and build command.

### P1.3 — Isolated smoke-test target

- Place experimental files under `experiments/tyra/`.
- Give the test a separate build entry point and output name, e.g.
  `TYRA_SMOKE.ELF`.
- The smoke test must not include or link the live HOSPITAL-PS2 gameplay modules.
- Initial scene: clear screen, static 3D geometry, camera movement, then one
  simple model/texture test if the official sample supports it.
- Keep the existing `make` target producing `HOSPITAL.ELF`.

### P1.4 — Validation

Required checks:

- Existing HOSPITAL host tests pass.
- Existing HOSPITAL release build still produces `HOSPITAL.ELF`.
- Tyra smoke target independently produces `TYRA_SMOKE.ELF`.
- Test ELF starts in PCSX2/ArmSX2 without a black screen or freeze.
- Camera and geometry render consistently for an extended test.
- Record ELF size and any available frame-time/draw diagnostics.
- No existing save format or gameplay behavior changes.

### P1.5 — Go/no-go review

Proceed to a later adapter prototype only if the smoke test is reproducible and
the rendering/resource ownership model is understood. Otherwise keep gsKit as
the production renderer and close or revise the experiment without merging it.

## Future integration boundary (not implemented in Phase 1)

If Phase 1 passes, a later phase may define a narrow C ABI, for example:

- C gameplay calls a small renderer interface.
- C++ Tyra implementation owns Tyra objects and translates renderer commands.
- C-facing functions use fixed-width types and opaque handles.
- No C++ STL types, exceptions, or compiler-specific object layouts cross the
  boundary.
- Ownership and lifetime of models, textures, camera state, and frame submission
  are explicit.
- The original gsKit path remains available as a fallback until parity is proven.

This is a design direction only. No adapter or mixed-renderer execution is
introduced by this Phase 1 commit.

## Rollback

Because this phase is isolated on `experiment/tyra-phase1` and begins with a
documentation-only commit, rollback is simply to continue using `develop`.
Do not cherry-pick or merge experimental commits into the production branch
until the go/no-go review is approved.


## Initial upstream audit (2026-12-30)

The official `h4570/tyra` README documents a PS2 game engine with a C++20
toolchain, VU1-based 3D rendering, 2D rendering, camera/mesh tutorials, OBJ/MD2
models, PNG textures, audio, and controller support. These capabilities make a
standalone renderer smoke test reasonable; they do not prove drop-in
compatibility with this repository's gsKit renderer.

Important items to resolve before adding Tyra as a dependency:

- The README license text says Apache-2.0, while its badge says MIT.
- A root `LICENSE` file was not available at the inspected `master` path.
- The upstream Docker Compose file uses the untagged `h4570/tyra` image.
- The upstream Dockerfile clones PS2DEV from its moving repository head rather
  than pinning a specific commit.

Therefore, Phase 1 must verify the exact tagged source, license text for the
selected revision, and toolchain image digest before vendoring, submoduling,
or relying on that image in CI. Do not copy Tyra source into HOSPITAL-PS2 until
the license discrepancy is resolved. Prefer a pinned official revision and a
reproducible build image.

Audit references:
- https://github.com/h4570/tyra
- https://github.com/h4570/tyra/releases
- https://github.com/h4570/tyra/blob/master/Dockerfile
- https://github.com/h4570/tyra/blob/master/docker-compose.yml


## Phase 1.2 checkpoint (2026-12-30)

The upstream source audit is recorded in [UPSTREAM_AUDIT.md](UPSTREAM_AUDIT.md).

- [x] Inspect the official README and the official Hello tutorial structure.
- [x] Inspect the published release list; `v2.7.3` is the newest listed release returned by the GitHub releases endpoint and was published on 2024-02-12.
- [x] Inspect repository license metadata and the README/license-file references.
- [x] Inspect Dockerfile and Docker Compose for toolchain pinning.
- [ ] Resolve the Apache-2.0 / MIT badge / missing root LICENSE discrepancy.
- [ ] Resolve immutable Tyra, PS2DEV, VCLPP and container image revisions.
- [ ] Build the official Hello sample in a reproducible environment and record compiler output.

**Checkpoint result: upstream audit completed; toolchain verification is not yet passed.**
The license and reproducibility items are blockers. Do not create or merge
`TYRA_SMOKE.ELF` build integration until they are resolved. No Tyra source,
build script, production source file, or existing workflow has been changed.


## Phase 1.2.1 checkpoint (2026-12-30)

The exact Tyra release source is now identified:
- Tag: `v2.7.3`
- Commit: `1e396fb1a319f5f11832a4e05813cd895e0eb336` (GitHub-verified)
- The inspected current upstream `master` is a different, later commit:
  `b4be27a2f6f9bde4f3240cb3f3bfb70f18c1e050`.

The official Hello sample build order is documented: build `engine` first, then
build `tutorials/01-hello`. The sample target is `tutorial_01.elf`.

License evidence is now described precisely in `UPSTREAM_AUDIT.md`: GitHub
metadata and README state Apache-2.0; the README badge alt text says MIT; the
root LICENSE file is absent at the inspected refs; and VCLPP's license metadata
is unresolved. Do not vendor or redistribute third-party source/toolchain until
the notice and dependency-license audit is complete.

The official Dockerfile and workflow still rely on unpinned inputs (Ubuntu tag,
PS2DEV branch, VCLPP branch, moving VCL URL, and untagged `h4570/tyra` image).
Historical dependency SHAs are recorded as candidates only, not as validated
compatibility pins.

**Phase 1.2.1 status:** source pin and official build recipe documented.
**Not passed:** immutable image/toolchain verification, actual compiler version,
Hello ELF build, and emulator boot test. No Tyra code or build workflow has been
added to HOSPITAL-PS2.
