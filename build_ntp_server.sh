#!/usr/bin/env bash
# Build standalone executables of ntp_server for Linux and Windows
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
DIST_DIR="${SCRIPT_DIR}/dist"
BUILD_TMP="/tmp/build_ntp_server"

echo "=== Building standalone NTP Server binaries ==="
rm -rf "${DIST_DIR}" "${BUILD_TMP}"
mkdir -p "${DIST_DIR}" "${BUILD_TMP}"

cp "${SCRIPT_DIR}/ntp_server.py" "${BUILD_TMP}/"

# 1. Linux x86_64 build
echo "[1/2] Compiling for Linux (x86_64)..."
(
    cd "${BUILD_TMP}"
    if command -v pyinstaller >/dev/null 2>&1; then
        PYI="pyinstaller"
    elif [ -x "${HOME}/.local/bin/pyinstaller" ]; then
        PYI="${HOME}/.local/bin/pyinstaller"
    else
        echo "Error: pyinstaller not found. Install with: pip install pyinstaller" >&2
        exit 1
    fi
    "${PYI}" --onefile --clean -y --distpath "${DIST_DIR}" --name "ntp_server-linux-x86_64" ntp_server.py
)

# 2. Windows x86_64 build
echo "[2/2] Compiling for Windows (x86_64)..."
if command -v podman >/dev/null 2>&1 || command -v docker >/dev/null 2>&1; then
    CONTAINER_ENGINE="podman"
    if ! command -v podman >/dev/null 2>&1; then
        CONTAINER_ENGINE="docker"
    fi
    "${CONTAINER_ENGINE}" run --rm -v "${BUILD_TMP}:/src:z" docker.io/cdrx/pyinstaller-windows \
        "pyinstaller --onefile --clean -y --distpath /src/dist_win --name ntp_server-windows-x86_64 ntp_server.py"
    cp "${BUILD_TMP}/dist_win/ntp_server-windows-x86_64.exe" "${DIST_DIR}/"
else
    echo "Warning: Container engine (podman/docker) not found; skipping Windows build." >&2
fi

echo ""
echo "=== Build Complete ==="
ls -lh "${DIST_DIR}"
