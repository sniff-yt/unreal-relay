#!/usr/bin/env bash
# Usage: extract-errors.sh <log dir>   → markdown summary on stdout.
# Pulls the lines that usually explain a failed UE build: compiler errors,
# UBT/UAT errors, cook errors, and the final AutomationTool result.
set -uo pipefail
dir="${1:-Logs}"
echo "## UE build summary"
if [ ! -d "$dir" ]; then echo "No log directory ($dir)."; exit 0; fi
main="$dir/uat.log"
if [ -f "$main" ]; then
  echo
  echo "**Result line:**"
  echo '```'
  grep -E "BUILD (SUCCESSFUL|FAILED)|AutomationTool exiting with ExitCode|RunUAT exit code" "$main" | tail -n 5
  echo '```'
fi
echo
echo "**Errors (first 60, deduplicated):**"
echo '```'
grep -rhE --include='*.log' --include='*.txt' \
  -e ': (fatal )?error[ :]' \
  -e 'error C[0-9]{4}' \
  -e 'Error: ' \
  -e 'LogCook: Error' \
  -e 'LogInit: Error' \
  -e 'UnrealBuildTool.*(ERROR|error)' \
  -e 'ld(\.lld)?: error' \
  -e 'undefined reference' \
  -e 'Unhandled Exception' \
  -e 'Assertion failed' \
  "$dir" 2>/dev/null | sed 's/^[[:space:]]*//' | awk '!seen[$0]++' | head -n 60
echo '```'
echo
echo "**Warnings count:** $(grep -rhcE ': warning[ :]|Warning: ' "$dir" 2>/dev/null | awk '{s+=$1} END{print s+0}')"
