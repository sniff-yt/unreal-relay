# CLAUDE.md — Unreal Engine project built on GitHub Actions

You are editing an Unreal Engine 5.8 C++ project from a phone. There is **no
engine on this device**. Every compile, cook and package happens on GitHub
Actions (`.github/workflows/ue-build.yml`) inside Epic's official
`ghcr.io/epicgames/unreal-engine:dev-slim-5.8.x` container. A full cycle takes
roughly 30–90 minutes (most of it is pulling the ~24 GB engine image), so
batch your changes and get them right before pushing.

## Ground rules
- Code-only project: C++ in `Source/CubeDash/`, settings in `Config/*.ini`.
  No `.uasset`/`.umap` files unless the user adds them. Build the world in C++
  from engine content (`/Engine/BasicShapes/*`, `/Engine/Maps/Entry`).
- Any engine asset you load by path must be under a folder listed in
  `+DirectoriesToAlwaysCook` in `Config/DefaultGame.ini`, or it will be missing
  from the packaged game (works in the build, null at runtime).
- New `UCLASS` headers: `#include "Name.generated.h"` must be the LAST include.
  New modules: add to `CubeDash.uproject` and create `Source/<M>/<M>.Build.cs`.
  New engine modules you use (UMG, Niagara, EnhancedInput…) go in
  `PublicDependencyModuleNames` in `CubeDash.Build.cs`.
- Keep `Source/CubeDashEditor.Target.cs` — the cook step needs the editor module.
- Never commit `Binaries/ Intermediate/ Saved/ DerivedDataCache/ Packaged/ Logs/ .ci/`.
- Never print, echo, commit or paste tokens (`GH_TOKEN`, `EPIC_GHCR_TOKEN`).
  Never copy engine files into the repo. Never add `pull_request_target`.
- Do not change the workflow's runner (`ubuntu-24.04`), disk cleanup or the
  public-repo check unless the user asks: they are what makes it fit.

## The loop
```bash
scripts/ci.sh check                     # static checks, ~1 s. Fix everything it reports.
scripts/ci.sh push "what changed"       # commit + push (push to main also auto-triggers a build)
id=$(scripts/ci.sh run Development)     # or: scripts/ci.sh last   (if the push already started one)
scripts/ci.sh wait "$id"                # polls every 60 s, prints the current step
scripts/ci.sh errors "$id"              # on failure: compiler/cook errors, deduplicated
scripts/ci.sh get "$id"                 # on success: downloads the packaged Linux game
# or all at once:
scripts/ci.sh cycle "what changed" Development
```
To avoid a double build, either push to a branch other than `main` and use
`run`, or push to `main` and use `last` + `wait` instead of `run`.

Raw gh equivalents if the script is unavailable:
`gh workflow run ue-build.yml -f config=Development`,
`gh run list --workflow ue-build.yml -L 3`,
`gh run view <id> --json status,conclusion,jobs`,
`gh run view <id> --log-failed | tail -200`,
`gh run download <id> -n ue-logs -D .ci/<id>/logs`.

## Reading failures (which step failed tells you who must act)
| Failed step | Meaning | Action |
|---|---|---|
| Preflight – repo visibility | repo is private | tell the user; the repo must be public (or use a self-hosted runner) |
| Preflight – can this token read | secret missing / PAT wrong / account not in @EpicGames | tell the user exactly which (the error says); you cannot fix it |
| Check free disk / Pull | runner short on disk or GHCR hiccup | re-run once with `scripts/ci.sh run`; if it repeats, report |
| Build, cook… | your code or config | `scripts/ci.sh errors <id>`; fix; loop |

Typical build errors and fixes:
- `fatal error: 'X.h' file not found` → wrong include path or missing module in Build.cs.
- `undefined reference to ...` / `unresolved external` → module dependency missing in Build.cs.
- `LogCook: Error` / `Unable to load package` → asset path wrong or not in DirectoriesToAlwaysCook.
- UHT errors (`Unable to find ...generated.h`, `Missing GENERATED_BODY`) → fix the UCLASS header.
- `ExitCode=25` → cook failed; `ExitCode=6` / `Compilation failed` → compile failed.

## Iteration discipline
- Fix ALL errors from one run before pushing again; read the first error first
  (later ones are often cascades).
- If the same error survives two fix attempts, stop and report to the user
  with the error text and what you tried.
- After a success, tell the user the run URL and the artifact name
  (`game-linux-<Config>`); the build runs on a Linux x86_64 PC with Vulkan
  (`CubeDash.sh`). Set `release=true` on `run` to publish a GitHub Release.

## Sample game (Cube Dash)
`ACubeDashGameMode` builds the arena at runtime, spawns 10 gems per wave and
keeps a 60 s timer; `ACubeDashPawn` is a WASD cube with a spring-arm camera;
`ACubeDashHUD` draws score/time with `DrawText`. Replace freely.
