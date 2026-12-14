#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
if ! command -v emcc >/dev/null; then
  q3_sdk="${EMSDK:-../emsdk}"
  if [[ ! -f "$q3_sdk/emsdk_env.sh" ]]; then
    echo 'Activate Emscripten 3.1.74 first: source /path/to/emsdk/emsdk_env.sh' >&2
    exit 1
  fi
  source "$q3_sdk/emsdk_env.sh" >/dev/null 2>&1
fi
mkdir -p build-host
make -C lcc BUILDDIR=../build-host CFLAGS='-O2 -std=gnu89 -fcommon -D_FORTIFY_SOURCE=0 -Wno-error=implicit-function-declaration -Wno-error=int-conversion' rcc cpp
cc -O2 -std=gnu89 -fcommon -Wno-error=implicit-function-declaration q3asm/q3asm.c q3asm/cmdlib.c -o build-host/q3asm -lm
python3 web/build_qvms.py
python3 web/fetch_demo.py
emcmake cmake -S . -B build-wasm -DCMAKE_BUILD_TYPE=Release
cmake --build build-wasm -j "${Q3_BUILD_JOBS:-8}"
echo 'Run: python3 -m http.server 8003 --bind 127.0.0.1 --directory build-wasm'
