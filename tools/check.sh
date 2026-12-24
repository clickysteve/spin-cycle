#!/usr/bin/env bash
# Runs every test at once, each part on its own core:  tools/check.sh [build folder] [engine]     engine: only the ones that need no plugin
cd "$(dirname "$0")/.." || exit 1
B="${1:-build}"; OUT="$(mktemp -d)"; trap 'rm -rf "$OUT"' EXIT; bad=0; pids=(); names=()
start() { local name="$1"; shift; "$@" > "$OUT/$name" 2>&1 & pids+=($!); names+=("$name"); }
for part in physics behaviour rates; do start "$part" "$B/EngineTests" "$part"; done
for i in 0 1 2 3; do start "programmes$i" "$B/EngineTests" programmes $i 4; done
[[ "${2:-}" == engine ]] || for part in state audio window presets; do start "plugin-$part" "$B/ProcessorTests" "$part"; done
for i in "${!pids[@]}"; do wait "${pids[$i]}" || { bad=1; echo "FAILED: ${names[$i]}"; }; echo "== ${names[$i]}"; cat "$OUT/${names[$i]}"; done
exit $bad
