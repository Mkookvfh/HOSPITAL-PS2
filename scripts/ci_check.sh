#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
echo "[CI] checking new performance foundation for float"
if grep -n "float" src/fixedmath.c src/mempool.c src/profiler.c src/size_asserts.c; then
    echo "ERROR: float is forbidden in performance foundation source files"
    exit 1
fi
echo "[CI] auditing legacy float usage (whole-renderer migration is Phase 2)"
if grep -rn "float" src/ --include='*.c' --include='*.h' >/tmp/hospital-float-audit.txt; then
    cat /tmp/hospital-float-audit.txt
    echo "[CI] legacy float usages remain; strict repository-wide failure is deferred to Phase 2"
fi
make test
