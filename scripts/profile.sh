#!/usr/bin/env bash
set -euo pipefail
exec "$(dirname "$0")/dev.sh" engine "${1:-bench}" "${2:-}"
