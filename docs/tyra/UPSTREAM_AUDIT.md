# Tyra upstream audit — Phase 1.2.1

Audit date: 2026-12-30
Repository: https://github.com/h4570/tyra

## 1. Exact Tyra source revision

The official release tag `v2.7.3` resolves directly to commit:

```
1e396fb1a319f5f11832a4e05813cd895e0eb336
```

The tag commit is GitHub-verified. The release was published on 2024-02-12.

The current upstream `master` at audit time resolves to:

```
b4be27a2f6f9bde4f3240cb3f3bfb70f18c1e050
```

That is a later commit (2026-10-19), not the same source as `v2.7.3`. Do not mix the release tag and moving branch when reproducing builds.

**Phase 1 source pin candidate:** `v2.7.3` / `1e396fb1a319f5f11832a4e05813cd895e0eb336`. This is a source pin only; no build-success claim is made.

## 2. License evidence and remaining caution

For the repository, GitHub API metadata reports SPDX `Apache-2.0`. The README's License section states Apache License 2.0. The official Hello sample source also contains an Apache-2.0 copyright/license header.

However:
- The README badge's alternative text says `MIT License`, while its target is a dynamic GitHub license badge.
- A root `LICENSE` file is absent at both `v2.7.3` and inspected `master` refs, despite the README telling readers to see that file.
- The VCLPP dependency repository reports license metadata as `NOASSERTION` / `Other`; its license terms need separate review.

This is more precise than treating the badge alone as proof that Tyra is MIT-licensed. Current evidence points to Apache-2.0 for Tyra, but the missing license text and VCLPP's unresolved license metadata mean the third-party redistribution audit is incomplete.

**Decision:** keep Tyra as an external, pinned checkout for an isolated experiment. Do not copy or vendor Tyra/VCLPP files into HOSPITAL-PS2, or redistribute a bundled toolchain, until the missing license texts and third-party notices are confirmed. This is an engineering caution, not legal advice.

## 3. Official sample build structure

At the pinned `v2.7.3` revision:

- `tutorials/01-hello/Makefile` sets `SRCEXT := cpp`, links `-ltyra`, and includes `tutorials/Makefile.tutorials-base`.
- `tutorials/Makefile.tutorials-base` links `engine/bin/libtyra.a` and adds `engine/inc`.
- `engine/Makefile` builds `engine/bin/libtyra.a`.
- `tutorials/01-hello/src/main.cpp` creates `Tyra::Engine`, creates the tutorial game object, and calls `engine.run(&game)`.
- The official CI builds the engine first, then the Hello tutorial with `make clean all -C engine` and `make clean all -C tutorials/01-hello`.

The Hello sample output target is `tutorial_01.elf` in its `bin` directory. A later HOSPITAL smoke target may rename/copy the artifact to `TYRA_SMOKE.ELF`, but must keep its own output directory.

## 4. Toolchain reproducibility findings

The pinned Tyra Dockerfile at `v2.7.3` does not pin its inputs:

- `FROM ubuntu:20.04` uses a mutable image tag without a digest.
- PS2DEV is cloned from the default branch without a commit checkout.
- VCLPP is cloned from the default branch without a commit checkout.
- VCL is downloaded from Tyra's moving `master/assets/vcl` URL rather than the pinned Tyra tag.
- Tyra's official CI and Docker Compose use `h4570/tyra` without an explicit tag or digest (Docker therefore defaults to `latest`).

The following are **historical candidate revisions only**, not yet build-validated with Tyra:
- PS2DEV commit near the Tyra v2.7.3 release date: `c66c4d65146d269fc451fd4a68ff53730c3aa0c4`.
- VCLPP commit near that date: `6d787b640efaf793f5993ded336951e4136dc3d3`.
- Tyra VCL binary should be taken from the pinned Tyra commit/tag, not from moving `master`.

Current dependency heads are substantially newer and must not be substituted without a compatibility test:
- PS2DEV current inspected commit: `b8ca57a4b2db39f0d5eb045457ba7dcc3923d1e6`.
- VCLPP current inspected commit: `95911cd3f6842978b403b6f3a9d1dbcdfe21f09e`.

The actual compiler version and Docker image digest remain unverified. The repository's source-level workflow does not establish those values.

## 5. Phase 1.2.1 result

- [x] Resolve the Tyra release tag to an exact commit SHA.
- [x] Distinguish the pinned release from current upstream master.
- [x] Correctly identify the Tyra license evidence and outstanding notice gaps.
- [x] Inspect the official Hello build commands and CI sequence.
- [x] Identify the unpinned container and dependency inputs.
- [ ] Verify an immutable container digest or build a fully pinned experimental image.
- [ ] Record the actual compiler version from that image.
- [ ] Build the official Hello ELF in GitHub Actions.
- [ ] Confirm the resulting ELF starts in PCSX2/ArmSX2.

**Result: source pin and build recipe are documented; reproducible toolchain and ELF build are NOT yet passed.**

## Upstream files checked

- https://github.com/h4570/tyra/tree/v2.7.3
- https://github.com/h4570/tyra/blob/v2.7.3/README.MD
- https://github.com/h4570/tyra/blob/v2.7.3/Dockerfile
- https://github.com/h4570/tyra/blob/v2.7.3/docker-compose.yml
- https://github.com/h4570/tyra/blob/v2.7.3/.github/workflows/master-build.yml
- https://github.com/h4570/tyra/blob/v2.7.3/tutorials/01-hello/Makefile
- https://github.com/h4570/tyra/blob/v2.7.3/tutorials/01-hello/src/main.cpp
- https://github.com/ps2dev/ps2dev/commit/c66c4d65146d269fc451fd4a68ff53730c3aa0c4
- https://github.com/glampert/vclpp/commit/6d787b640efaf793f5993ded336951e4136dc3d3
