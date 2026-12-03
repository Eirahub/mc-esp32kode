#!/usr/bin/env sh
# Sender en kode til relay akkurat slik ESP32 gjør. Bruk den for å teste uten ESP32.
#
# Eksempel:
#   sh send-kode.sh 1352
#   URL=http://192.168.1.50:8081/trigger/esp32-kode API_KEY=min-nokkel sh send-kode.sh 1352
KODE=${1:?Bruk: send-kode.sh <kode>}
URL=${URL:-http://127.0.0.1:8081/trigger/esp32-kode}

if [ -n "${API_KEY:-}" ]; then
  curl -sS -X POST "$URL" -H "Content-Type: application/json" -H "X-Api-Key: $API_KEY" -d "{\"data\":{\"code\":\"$KODE\"}}"
else
  curl -sS -X POST "$URL" -H "Content-Type: application/json" -d "{\"data\":{\"code\":\"$KODE\"}}"
fi
echo
