#!/usr/bin/env bash
# run_all.sh — сборка, тесты, Doxygen-документация (Linux/macOS).
# Аналог run_all.bat из ТЗ, но для POSIX-систем.
# Использование: ./run_all.sh
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "${SCRIPT_DIR}"

BUILD_DIR="${SCRIPT_DIR}/build"
SRC_DIR="${SCRIPT_DIR}/src"
HTML_DIR="${SCRIPT_DIR}/doc/html"
DOXYFILE="${SCRIPT_DIR}/Doxyfile"

JOBS="$(nproc 2>/dev/null || sysctl -n hw.ncpu 2>/dev/null || echo 2)"


echo " [STEP 1/3] Compiling and Testing..."

mkdir -p "${BUILD_DIR}"
cmake -S "${SRC_DIR}" -B "${BUILD_DIR}" -DCMAKE_BUILD_TYPE=Debug
cmake --build "${BUILD_DIR}" -j"${JOBS}"

if command -v ctest >/dev/null 2>&1; then
    ctest --test-dir "${BUILD_DIR}" --output-on-failure
else
    echo "[warn] ctest не найден в PATH" >&2
fi


echo " [STEP 2/3] Generating Doxygen Docs..."

if command -v doxygen >/dev/null 2>&1; then
    mkdir -p "${HTML_DIR}"
    doxygen "${DOXYFILE}"
    echo "Docs: ${HTML_DIR}/index.html"
else
    echo "[warn] doxygen не установлен" >&2
fi

echo " [STEP 3/3] Execution Finished Successfully!"
