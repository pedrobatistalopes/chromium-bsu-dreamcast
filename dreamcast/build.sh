#!/usr/bin/env bash
# All generated files remain in dreamcast/. SDK is only read.
set -euo pipefail
DC_BUILD_ROOT="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
DC_KOS_ENV="${DC_KOS_ENV:-${KOS_BASE:-/home/pedro/Dreamcast/sdk/kos}/environ.sh}"
# KOS environment scripts are not nounset-safe.
set +u
source "$DC_KOS_ENV"
set -u
exec make -f "$DC_BUILD_ROOT/Makefile" "$@"
