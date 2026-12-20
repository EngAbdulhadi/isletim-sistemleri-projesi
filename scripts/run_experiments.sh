#!/usr/bin/env bash
# Tüm deneyleri sırayla çalıştırır, logları logs/ altına yazar ve özet tablo üretir.
# Kullanım: bash scripts/run_experiments.sh [saniye]   (saniye verilirse t: değeri geçersiz kılınır)
cd "$(dirname "$0")/.." || exit 1
make -s || exit 1
mkdir -p logs

SURE_ARG=""
[ -n "$1" ] && SURE_ARG="-t $1"

OUT=logs/sonuclar.md
{
  echo "| Deney | Üretilen | Tüketilen | Verim (öğe/sn) | Ort. bloke (ms/işlem) | Ort. tamponda kalma (ms) | Toplam bloke (sn) | Kilitlenme | CPU % |"
  echo "|---|---|---|---|---|---|---|---|---|"
} > "$OUT"

for cfg in configs/deney*.conf; do
  ad=$(basename "$cfg" .conf)
  echo ">>> $ad çalışıyor..."
  ./bin/ossim "$cfg" -l 0 $SURE_ARG > "logs/$ad.log" 2>&1
  satir=$(grep '^SUMMARY' "logs/$ad.log" | tail -1)
  al() { echo "$satir" | tr ' ' '\n' | grep "^$1=" | cut -d= -f2; }
  echo "| $ad | $(al produced) | $(al consumed) | $(al throughput) | $(al avg_block_ms) | $(al avg_residence_ms) | $(al total_blocked_s) | $(al deadlocks) | $(al cpu_pct) |" >> "$OUT"
done

echo
cat "$OUT"
