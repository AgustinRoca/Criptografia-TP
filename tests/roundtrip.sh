#!/bin/sh
# Distribuye un secreto aleatorio en n sombras y verifica que se recupera igual,
# para k = 4, 5 y 6. Las imagenes miden 40x30 (1200 pixeles, divisible por 4, 5 y 6).
set -e

cd "$(dirname "$0")"
SS=../ss
WORK=tmp

for k in 4 5 6; do
    rm -rf "$WORK"
    mkdir -p "$WORK/sombras"
    python3 bmp.py generar "$WORK/secreto.bmp" 40 30 "$k"
    n=$((k + 2))
    i=1
    while [ "$i" -le "$n" ]; do
        python3 bmp.py generar "$WORK/sombras/sombra$i.bmp" 40 30 "$((k * 100 + i))"
        i=$((i + 1))
    done

    "$SS" d "$WORK/secreto.bmp" "$k" "$WORK/sombras"
    "$SS" r "$WORK/recuperado.bmp" "$k" "$WORK/sombras"
    python3 bmp.py comparar "$WORK/secreto.bmp" "$WORK/recuperado.bmp"
    echo "k=$k n=$n: OK"
done

rm -rf "$WORK"
