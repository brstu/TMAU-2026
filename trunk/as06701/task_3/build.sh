#!/usr/bin/env bash
# build.sh — сборка + запуск симуляции + построение графика.
#
# Использование:
#   ./build.sh [C++ args...] [-- Python args...]
#
# Аргументы до первого "--" уходят в ./build/aaaaa, после — в src/plot.py.
# Оба режима (open-loop и PID closed-loop) поддерживаются одинаково.
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "${SCRIPT_DIR}"

# --- Разделение аргументов по первому "--" ---
CPP_ARGS=()
PY_ARGS=()
SEP="cpp"
for arg in "$@"; do
    if [[ "${SEP}" = "cpp" && "${arg}" = "--" ]]; then
        SEP="py"
        continue
    fi
    if [[ "${SEP}" = "cpp" ]]; then
        CPP_ARGS+=("${arg}")
    else
        PY_ARGS+=("${arg}")
    fi
done

# --- Если в C++ args есть --help/-h, только собираем и печатаем справку ---
for arg in ${CPP_ARGS[@]+"${CPP_ARGS[@]}"}; do
    if [[ "${arg}" = "--help" || "${arg}" = "-h" ]]; then
        echo ">>> --help/-h detected: build + show help only."
        mkdir -p build
        cmake -S src -B build -DCMAKE_BUILD_TYPE=Release >/dev/null
        cmake --build build -j"$(nproc 2>/dev/null || sysctl -n hw.ncpu 2>/dev/null || echo 2)"
        ./build/aaaaa --help
        exit 0
    fi
done

# --- Выбор интерпретатора Python ---
if   command -v python3 >/dev/null 2>&1; then PYTHON=python3
elif command -v python  >/dev/null 2>&1; then PYTHON=python
else
    echo "ERROR: neither python3 nor python found in PATH" >&2
    exit 1
fi

# --- Сборка ---
JOBS="$(nproc 2>/dev/null || sysctl -n hw.ncpu 2>/dev/null || echo 2)"
echo ">>> [1/3] Configure + build (jobs=${JOBS})"
mkdir -p build
cmake -S src -B build -DCMAKE_BUILD_TYPE=Release >/dev/null
cmake --build build -j"${JOBS}"

# --- Запуск симуляции ---
echo ">>> [2/3] Run: ./build/aaaaa ${CPP_ARGS[*]:-<no args>}"
./build/aaaaa ${CPP_ARGS[@]+"${CPP_ARGS[@]}"}

# --- Определяем CSV: последний --out, иначе output.csv (default из main.cpp) ---
CSV="output.csv"
prev=""
for arg in ${CPP_ARGS[@]+"${CPP_ARGS[@]}"}; do
    if [[ "${prev}" = "--out" ]]; then
        CSV="${arg}"
    fi
    prev="${arg}"
done

if [[ ! -f "${CSV}" ]]; then
    echo "[error] CSV not produced: ${CSV}" >&2
    echo "        Check the C++ args above; default output is output.csv." >&2
    exit 1
fi

# --- График ---
echo ">>> [3/3] Plot: ${PYTHON} src/plot.py --csv ${CSV} ${PY_ARGS[*]:-<no extra args>}"
"${PYTHON}" src/plot.py --csv "${CSV}" ${PY_ARGS[@]+"${PY_ARGS[@]}"}

echo
echo ">>> Done. CSV: ${CSV}"
