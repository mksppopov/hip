#!/usr/bin/env sh
set -eu

ROCM_COMPAT_LIBRARY_DIR="${ROCM_COMPAT_LIBRARY_DIR:-/snap/mesa-2404/1165/usr/lib/x86_64-linux-gnu}"
if [ -n "${LD_LIBRARY_PATH:-}" ]; then
    export LD_LIBRARY_PATH="${ROCM_COMPAT_LIBRARY_DIR}:${LD_LIBRARY_PATH}"
else
    export LD_LIBRARY_PATH="${ROCM_COMPAT_LIBRARY_DIR}"
fi

exec /opt/rocm/llvm/bin/clang++ "$@"
