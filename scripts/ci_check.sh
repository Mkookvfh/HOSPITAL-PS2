#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
echo "[CI] checking float in new performance foundation"
if grep -nE '\\bfloat\\b' include/fixedmath.h include/mempool.h include/profiler.h src/fixedmath.c src/mempool.c src/profiler.c src/size_asserts.c; then exit 1; fi
echo "[CI] legacy renderer float audit (Phase 2 migration required)"
if grep -rn "float" src/ --include='*.c' --include='*.h' >/tmp/hospital-float-audit.txt; then
    cat /tmp/hospital-float-audit.txt
    echo "[CI] legacy float found; strict whole-src grep is deferred to Phase 2"
fi
make test
