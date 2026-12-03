# ue-actions — Unreal Engine builds on free GitHub Actions

Template repo: push UE C++ code, get a packaged **Linux** game back as an
artifact (or GitHub Release). Made for Claude Code running in Relay Code on a
phone: no engine on the device, everything compiles in Epic's official
container on GitHub's runners.

## One-time setup (the account owner must do these)
1. **Link GitHub ↔ Epic**: sign in at unrealengine.com → Account → *Linked
   accounts* → GitHub → Continue → accept the UE EULA → **Authorize EpicGames**.
2. **Accept the @EpicGames org invite** from GitHub's email within 7 days.
   Check: https://github.com/EpicGames/UnrealEngine opens (404 = not linked yet).
3. **Create a classic PAT** (Settings → Developer settings → Personal access
   tokens → *Tokens (classic)*) with **only `read:packages`**, expiry e.g. 90 days.
   GitHub Packages only accepts classic PATs (docs: "only supports authentication using a personal access token (classic)").
4. Create a **public** repo from this template and add it as repository secret
   **`EPIC_GHCR_TOKEN`**. If the token belongs to an account other than the repo
   owner, also add repository variable `EPIC_GHCR_USER` = that username.
5. For Claude Code on the phone: a separate token for `gh` (classic `repo` +
   `workflow`, or fine-grained: Contents RW, Actions RW, Workflows RW on this repo).

## Why public?
| | public repo runner | private repo runner |
|---|---|---|
| CPU / RAM | 4 / 16 GB | 2 / 8 GB |
| free disk at start | ~92–95 GB (150 GB disk) | ~13–17 GB (75 GB disk) |
| after cleanup | ~118 GB | ≤ ~50 GB |
| UE dev-slim 5.8 image | 24 GB compressed, **57.4 GB** extracted | does not fit |
| cost | free, unlimited minutes | billed minutes |

Only your game code is public. The engine is pulled at run time with your
token and never stored in the repo, a cache, or an artifact.

## Files
- `.github/workflows/ue-build.yml` — preflight (visibility, token, image access), disk cleanup, GHCR login, pull, cache, BuildCookRun, error summary, artifacts, optional release.
- `scripts/build-in-container.sh` — the RunUAT command run inside the image.
- `scripts/extract-errors.sh` — turns logs into a short markdown error list.
- `scripts/ci.sh` — local driver: check / push / run / wait / errors / get / tags / cycle.
- `CubeDash.uproject`, `Source/`, `Config/` — tiny code-only sample game.
- `CLAUDE.md`, `.claude/skills/ue-actions/SKILL.md` — instructions for Claude Code.

## Not supported here
- **Android**: Epic's prebuilt Linux image only targets Linux. Android needs a
  custom engine image built from source with Android SDK/NDK, which does not
  fit a free runner; use a self-hosted runner for that.
- Windows/macOS packages (no Windows dev image; Mac needs a Mac).
