#!/usr/bin/env bash
# Runs INSIDE ghcr.io/epicgames/unreal-engine:dev-slim-* with the repo at /project.
# Builds the game + editor module, cooks, stages, paks and archives to /project/Packaged.
set -euo pipefail

UE_ROOT=/home/ue4/UnrealEngine
UE_CONFIG="${UE_CONFIG:-Development}"
UE_MAP="${UE_MAP:-/Engine/Maps/Entry}"

shopt -s nullglob
projects=(/project/*.uproject)
if [ "${#projects[@]}" -ne 1 ]; then
  echo "error: expected exactly one .uproject in the repo root, found ${#projects[@]}" >&2
  exit 2
fi
PROJECT="${projects[0]}"

echo "== engine: $(cat "$UE_ROOT/Engine/Build/Build.version" | tr -d '\n ')"
echo "== project: $PROJECT  config: $UE_CONFIG  map: $UE_MAP"
echo "== cpus: $(nproc)  mem: $(free -g | awk '/Mem:/{print $2}') GB"

mkdir -p /project/Logs
set +e
"$UE_ROOT/Engine/Build/BatchFiles/RunUAT.sh" BuildCookRun \
  -project="$PROJECT" \
  -noP4 -utf8output -unattended \
  -platform=Linux \
  -clientconfig="$UE_CONFIG" \
  -build -cook -stage -pak -archive \
  -map="$UE_MAP" \
  -nodebuginfo \
  -archivedirectory=/project/Packaged \
  2>&1 | tee /project/Logs/uat.log
rc=${PIPESTATUS[0]}
set -e

# Copy any editor/cook logs the project wrote under Saved/ so they get uploaded.
if [ -d /project/Saved/Logs ]; then cp -r /project/Saved/Logs /project/Logs/Saved-Logs || true; fi
echo "== RunUAT exit code: $rc"
exit "$rc"
