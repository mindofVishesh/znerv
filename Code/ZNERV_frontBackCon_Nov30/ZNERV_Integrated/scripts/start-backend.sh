#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../backend"
: "${ZNERV_PASSWORD:?Set ZNERV_PASSWORD}"
: "${ZNERV_TOTP_SECRET:?Set ZNERV_TOTP_SECRET}"
exec .venv/bin/python -m uvicorn main:app --host 127.0.0.1 --port 8000
