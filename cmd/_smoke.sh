#!/usr/bin/env bash
# Smoke-run the built Skazki app: boot, capture console, classify the end.
#   exit 0  = alive past the timeout;  exit 2  = exited early (see $LOG)
EXE=/e/Projects/Skazki-recomp/build/recomp/Skazki.exe
LOG=${1:-/tmp/skazki_smoke.log}
DISCOVERY=/e/Projects/Skazki-recomp/logs/discovered.txt
rm -f "$LOG"
cd /e/Projects/Skazki-recomp
RECOMP_DISCOVERY="$DISCOVERY" "$EXE" > "$LOG" 2>&1 &
PID=$!
for i in $(seq 1 45); do
    sleep 1
    if ! kill -0 $PID 2>/dev/null; then
        wait $PID; RC=$?
        echo "== exited after ${i}s, code $RC =="
        tail -25 "$LOG"
        exit 2
    fi
done
kill $PID 2>/dev/null
echo "== still alive after 45s =="
tail -10 "$LOG"
exit 0
