#!/usr/bin/env bash
# Local driver for the UE GitHub Actions build. Used by Claude Code (and humans).
#
#   scripts/ci.sh check                 # sanity-check local files before pushing
#   scripts/ci.sh push "message"        # commit everything and push to origin
#   scripts/ci.sh run [config] [release]# dispatch ue-build.yml, print run id
#   scripts/ci.sh wait <run-id>         # poll until done; prints the step it is on
#   scripts/ci.sh errors <run-id>       # download ue-logs and print the error summary
#   scripts/ci.sh get <run-id>          # download the packaged game artifact
#   scripts/ci.sh last                  # id of the newest ue-build run
#   scripts/ci.sh tags                  # list Epic dev-slim tags (needs EPIC_GHCR_TOKEN in env)
#   scripts/ci.sh cycle "message" [config]  # push + run + wait + errors-on-failure
#
# Needs: git, gh (authenticated via GH_TOKEN or `gh auth login`), jq, curl.
# Never prints tokens.
set -euo pipefail
set +x

WF=ue-build.yml
POLL=${POLL:-60}
cd "$(git rev-parse --show-toplevel)"

need() { command -v "$1" >/dev/null 2>&1 || { echo "missing tool: $1" >&2; exit 3; }; }

cmd_check() {
  local ok=1 n
  n=$(find . -maxdepth 1 -name '*.uproject' | wc -l)
  [ "$n" -eq 1 ] || { echo "FAIL: need exactly one .uproject in repo root (found $n)"; ok=0; }
  for f in ./*.uproject; do jq -e '.Modules|length>0' "$f" >/dev/null || { echo "FAIL: $f has no Modules / bad JSON"; ok=0; }; done
  for m in $(jq -r '.Modules[].Name' ./*.uproject); do
    [ -f "Source/$m/$m.Build.cs" ] || { echo "FAIL: Source/$m/$m.Build.cs missing"; ok=0; }
  done
  ls Source/*.Target.cs >/dev/null 2>&1 || { echo "FAIL: no Source/*.Target.cs"; ok=0; }
  ls Source/*Editor.Target.cs >/dev/null 2>&1 || { echo "FAIL: no editor target (cook needs it)"; ok=0; }
  # every header with UCLASS/USTRUCT must include its own .generated.h last
  while IFS= read -r h; do
    base=$(basename "$h" .h)
    last=$(grep -E '^#include' "$h" | tail -1)
    [[ "$last" == *"$base.generated.h"* ]] || { echo "FAIL: $h: last #include must be \"$base.generated.h\""; ok=0; }
  done < <(grep -rlE 'UCLASS|USTRUCT|UENUM|UINTERFACE' Source --include='*.h' || true)
  if git ls-files | grep -qiE '(^|/)(Binaries|Intermediate|Saved|DerivedDataCache)/'; then
    echo "FAIL: generated folders are tracked by git"; ok=0
  fi
  if git ls-files -z | xargs -0 -r du -k 2>/dev/null | awk '$1>51200{print}' | grep -q .; then
    echo "WARN: files over 50 MB are tracked (GitHub rejects >100 MB; use LFS for big assets)"
  fi
  command -v actionlint >/dev/null && { actionlint .github/workflows/*.yml || ok=0; }
  if [ "$ok" = 1 ]; then echo "check: OK"; else echo "check: FAILED"; return 1; fi
}

cmd_push() {
  need git
  local msg=${1:-"update"}
  git add -A
  if git diff --cached --quiet; then echo "nothing to commit"; else git commit -q -m "$msg"; fi
  git push -q origin HEAD
  git rev-parse HEAD
}

cmd_last() { need gh; gh run list --workflow "$WF" -L 1 --json databaseId -q '.[0].databaseId'; }

cmd_run() {
  need gh; need jq
  local config=${1:-Development} release=${2:-false} since id
  since=$(date -u +%Y-%m-%dT%H:%M:%SZ)
  gh workflow run "$WF" --ref "$(git rev-parse --abbrev-ref HEAD)" -f config="$config" -f release="$release" >/dev/null
  for _ in $(seq 1 30); do
    id=$(gh run list --workflow "$WF" --event workflow_dispatch -L 5 --json databaseId,createdAt \
         -q "[.[] | select(.createdAt >= \"$since\")][0].databaseId // empty")
    [ -n "$id" ] && { echo "$id"; return 0; }
    sleep 4
  done
  echo "could not find the dispatched run" >&2; return 1
}

cmd_wait() {
  need gh; need jq
  local id=$1 deadline=$(( $(date +%s) + 6*3600 + 600 )) j status concl step prev=""
  while :; do
    j=$(gh run view "$id" --json status,conclusion,jobs)
    status=$(jq -r .status <<<"$j"); concl=$(jq -r '.conclusion // ""' <<<"$j")
    step=$(jq -r '[.jobs[0].steps[]? | select(.status=="in_progress")][0].name // ""' <<<"$j")
    if [ "$step" != "$prev" ] && [ -n "$step" ]; then echo "$(date -u +%H:%M:%S) running: $step"; prev=$step; fi
    if [ "$status" = completed ]; then
      echo "run $id finished: $concl"
      jq -r '.jobs[0].steps[]? | select(.conclusion=="failure") | "failed step: \(.name)"' <<<"$j"
      [ "$concl" = success ]; return
    fi
    [ "$(date +%s)" -gt "$deadline" ] && { echo "timeout waiting for run $id" >&2; return 2; }
    sleep "$POLL"
  done
}

cmd_errors() {
  need gh
  local id=$1 dir=".ci/$1"
  rm -rf "$dir"; mkdir -p "$dir"
  if gh run download "$id" -n ue-logs -D "$dir/logs" 2>/dev/null; then
    if [ -f "$dir/logs/errors.md" ]; then cat "$dir/logs/errors.md"; else bash scripts/extract-errors.sh "$dir/logs"; fi
    echo; echo "(full logs in $dir/logs — uat.log is the main one)"
  else
    echo "no ue-logs artifact (failed before the build step). Failed step log tail:"
    gh run view "$id" --log-failed 2>/dev/null | tail -n 120
  fi
}

cmd_get() {
  need gh
  local id=$1
  rm -rf ".ci/$id/game"; mkdir -p ".ci/$id/game"
  gh run download "$id" -p 'game-linux-*' -D ".ci/$id/game"
  find ".ci/$id/game" -maxdepth 4 -name '*.sh' -print
}

cmd_tags() {
  need curl; need jq
  : "${EPIC_GHCR_TOKEN:?set EPIC_GHCR_TOKEN (classic PAT, read:packages) in the environment}"
  local user=${EPIC_GHCR_USER:-sniff-yt} tok
  tok=$(curl -s -u "$user:$EPIC_GHCR_TOKEN" "https://ghcr.io/token?service=ghcr.io&scope=repository:epicgames/unreal-engine:pull" | jq -r '.token // empty')
  [ -n "$tok" ] || { echo "ghcr.io refused the token (not linked to Epic, or wrong scope)" >&2; return 1; }
  curl -s -H "Authorization: Bearer $tok" "https://ghcr.io/v2/epicgames/unreal-engine/tags/list?n=10000" \
    | jq -r '.tags[]? | select(startswith("dev-slim-"))' | sort -V | tail -n 20
}

cmd_cycle() {
  local msg=${1:-"update"} config=${2:-Development} id
  cmd_check
  cmd_push "$msg" >/dev/null
  id=$(cmd_run "$config")
  echo "run id: $id  (https://github.com/$(gh repo view --json nameWithOwner -q .nameWithOwner)/actions/runs/$id)"
  if cmd_wait "$id"; then cmd_get "$id"; else cmd_errors "$id"; return 1; fi
}

sub=${1:-}; shift || true
case "$sub" in
  check) cmd_check ;;
  push) cmd_push "$@" ;;
  run) cmd_run "$@" ;;
  wait) cmd_wait "$@" ;;
  errors) cmd_errors "$@" ;;
  get) cmd_get "$@" ;;
  last) cmd_last ;;
  tags) cmd_tags ;;
  cycle) cmd_cycle "$@" ;;
  *) sed -n '2,15p' "$0"; exit 1 ;;
esac
