#!/bin/bash
# Play. Extra settings are passed through. A controller works over USB or Bluetooth.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"; cd "${NG2_BIN:-$ROOT/ng2/out/mac_pgo/Release}"
GPU=null; [ "${NG2_LIVE:-1}" = 0 ] && GPU=vulkan  # null: the native Metal renderer draws instead
exec ./ng2 --gpu.driver=$GPU --title.game_root="$ROOT/ng2/assets" --gpu.xenos.readback_resolve=fast \
  --gpu.xenos.readback_memexport=true --hid.mnk_mode=true --kernel.headless=true "$@"
