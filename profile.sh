#!/bin/bash

set -e

TARGET="./queries/executables/$1.out"

if [[ ! -f "$TARGET" ]]; then
  echo "Executable $TARGET not found."
  exit 1
fi

echo "[INFO] Launching program in background..."
$TARGET &
PID=$!

sleep 1
echo "[INFO] Attaching perf to PID $PID"
perf record -F 99 --call-graph dwarf -p $PID --output=perf.data &

PERF_PID=$!

read -p "[SCRIPT] Press Enter when processing begins (after first pause in program)"

read -p "[SCRIPT] Press Enter when processing ends (after second pause in program)"

echo "[INFO] Stopping perf..."
kill -INT $PERF_PID
wait $PERF_PID

wait $PID
echo "[INFO] Done. Run 'perf report' to analyze."
