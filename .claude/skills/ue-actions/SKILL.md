---
name: ue-actions
description: Build, cook and package an Unreal Engine C++ project on GitHub Actions (no local engine). Use when the user wants to make or change an Unreal game from the phone, trigger a UE build, read UE build errors, or fetch the packaged game.
---

# Unreal builds on GitHub Actions

The project repo (made from the `ue-actions` template) contains
`.github/workflows/ue-build.yml`, which pulls Epic's
`ghcr.io/epicgames/unreal-engine:dev-slim-5.8.x` image on a free public-repo
runner and runs `RunUAT BuildCookRun` for Linux.

1. `cd` into the repo and read its `CLAUDE.md` first. It has the rules.
2. Make changes in `Source/` and `Config/` only (code-only project).
3. `scripts/ci.sh check` → fix everything it reports.
4. `scripts/ci.sh cycle "<message>" Development` (push, dispatch, wait, then errors or artifact).
   Expect 30–90 min. While waiting, tell the user the run URL and do not push again.
5. On failure: read `scripts/ci.sh errors <id>`; fix the first real error; repeat.
   Stop after two failed attempts on the same error and report.
6. On success: report the artifact `game-linux-<Config>` / release link.

Preconditions only the user can satisfy (report them, never work around them):
- repo is public; secret `EPIC_GHCR_TOKEN` (classic PAT, `read:packages`) exists;
- the GitHub account is linked to Epic and has joined @EpicGames;
- `gh` is authenticated (`GH_TOKEN` with `repo` + `workflow`).

Android packages are NOT possible with Epic's prebuilt image (Linux targets only).
Never print tokens; never commit engine files.
