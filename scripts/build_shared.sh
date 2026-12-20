#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "${SCRIPT_DIR}/.." && pwd)"
HEADER_DIR="${REPO_ROOT}/headers"
OUT_DIR="${1:-.}"
CC="${CC:-cc}"

OS="$(uname -s)"
case "${OS}" in
  Linux*)
    OUT_FILE="${OUT_DIR}/libminiaudio.so"
    EXTRA_FLAGS="-fPIC -shared -lpthread -lm -ldl"
    ;;
  Darwin*)
    OUT_FILE="${OUT_DIR}/libminiaudio.dylib"
    EXTRA_FLAGS="-fPIC -dynamiclib -framework CoreFoundation -framework CoreAudio -framework AudioToolbox -lpthread -lm"
    ;;
  MINGW*|MSYS*|CYGWIN*)
    OUT_FILE="${OUT_DIR}/miniaudio.dll"
    EXTRA_FLAGS="-shared -lole32 -luser32"
    ;;
  *)
    echo "Unsupported OS: ${OS}" >&2
    exit 1
    ;;
esac

TMP_C="$(mktemp /tmp/miniaudio_shared_impl.XXXXXX.c)"
trap 'rm -f "${TMP_C}"' EXIT

cat > "${TMP_C}" << 'EOF'
#define MINIAUDIO_IMPLEMENTATION
#define MA_DLL
#include "miniaudio.h"
EOF

echo "Building ${OUT_FILE} using ${CC} ..."
# shellcheck disable=SC2086
"${CC}" -O2 -I "${HEADER_DIR}" "${TMP_C}" -o "${OUT_FILE}" ${EXTRA_FLAGS}

echo "Built ${OUT_FILE} successfully."
echo "Export LIN_MINIAUDIO_LIB=\"$(cd "$(dirname "${OUT_FILE}")" && pwd)/$(basename "${OUT_FILE}")\" to use it with Lin."
