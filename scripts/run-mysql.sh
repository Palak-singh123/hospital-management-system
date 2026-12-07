#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
if ! command -v cmake >/dev/null; then
  echo 'Install CMake (macOS: brew install cmake) and try again.' >&2; exit 1
fi
if command -v brew >/dev/null && brew --prefix mysql-client >/dev/null 2>&1; then
  prefix="$(brew --prefix mysql-client)"
  export PKG_CONFIG_PATH="$prefix/lib/pkgconfig${PKG_CONFIG_PATH:+:$PKG_CONFIG_PATH}"
fi
cmake -S . -B build -DHMS_BUILD_MYSQL=ON
cmake --build build --target hospital_mysql
export HMS_MYSQL_DB="${HMS_MYSQL_DB:-hospital_management}"
export HMS_MYSQL_HOST="${HMS_MYSQL_HOST:-127.0.0.1}"
export HMS_MYSQL_PORT="${HMS_MYSQL_PORT:-3306}"
if [[ -z "${HMS_MYSQL_USER:-}" ]]; then
  read -r -p 'MySQL username [hms_app]: ' HMS_MYSQL_USER
  export HMS_MYSQL_USER="${HMS_MYSQL_USER:-hms_app}"
fi
if [[ -z "${HMS_MYSQL_PASSWORD+x}" ]]; then
  read -r -s -p 'MySQL account password: ' HMS_MYSQL_PASSWORD; echo
  export HMS_MYSQL_PASSWORD
fi
exec ./build/hospital_mysql
