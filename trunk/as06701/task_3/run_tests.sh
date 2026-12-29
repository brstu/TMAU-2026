#!/usr/bin/env bash
# run_tests.sh — сборка + Google Test + gcovr (Linux / Arch).
# Использование: ./run_tests.sh [-h]
set -euo pipefail

cd "$(dirname "$0")"

if [[ "${1:-}" == "-h" || "${1:-}" == "--help" ]]; then
    cat <<'EOF'
Usage: ./run_tests.sh
  Собирает проект с покрытием, запускает ctest, генерирует coverage.html
EOF
    exit 0
fi

JOBS="${JOBS:-$(nproc)}"
BUILD_DIR="build"

echo " Configure + Build (jobs=$JOBS)"
mkdir -p "$BUILD_DIR"
cd "$BUILD_DIR"

cmake .. \
    -DCMAKE_BUILD_TYPE=Debug \
    -DENABLE_COVERAGE=ON
cmake --build . -j"$JOBS"

echo
echo " Running Google Test"
ctest --output-on-failure

echo
if command -v gcovr >/dev/null 2>&1; then
    echo "Генерация текстового отчета..."
    gcovr -r .. \
          --filter '../src/' \
          --exclude '.*main\.cpp' \
          --exclude '.*_deps.*' \
          --exclude '.*/usr/.*' \
          --gcov-ignore-errors=no_working_dir_found \
          --txt

    echo "Генерация HTML-отчета..."
    gcovr -r .. \
          --filter '../src/' \
          --exclude '.*main\.cpp' \
          --exclude '.*_deps.*' \
          --exclude '.*/usr/.*' \
          --gcov-ignore-errors=no_working_dir_found \
          --html-details coverage.html

    echo "HTML report: $(pwd)/coverage.html"

    # --- ЗАПУСК САЙТА ---
    echo "Запуск локального сервера для просмотра покрытия..."
    python3 -m http.server 8080 >/dev/null 2>&1 &
    SERVER_PID=$!
    sleep 1

    if command -v xdg-open >/dev/null 2>&1; then
        xdg-open "http://localhost:8080/coverage.html" 2>/dev/null
    else
        echo "Откройте вручную: http://localhost:8080/coverage.html"
    fi

    echo "Сервер работает. Нажмите [Enter], чтобы остановить его..."
    read -r
    kill "$SERVER_PID" 2>/dev/null || true
    echo "Сервер остановлен."
else
    echo "[warn] gcovr not found. Install: sudo pacman -S gcovr"
fi

cd ..
echo
echo "ALL TESTS PASSED."


