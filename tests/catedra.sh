#!/bin/sh
# Recupera el secreto de las seis sombras (k = 6) que dio la catedra en 2021 y lo compara con Tucuman.bmp, el
# secreto que se recupero entonces. Ya no estan en el arbol, asi que se sacan de la historia del repositorio.
# Las sombras originales no traen el bit de paridad, asi que tiene que haber avisos.
set -e

cd "$(dirname "$0")"
SS=../ss
WORK=tmp-catedra
SOMBRAS=9fcdae6254badcdad448ee7a6473e8d2ad964c74 # Agrega las sombras de la catedra
SECRETO=fa623155f0e39ce18c121a63093d1b5e68089923 # Agrega el secreto recuperado

if ! git cat-file -e "$SOMBRAS^{commit}" 2> /dev/null || ! git cat-file -e "$SECRETO^{commit}" 2> /dev/null; then
    if [ -n "$CI" ]; then
        echo "Falta la historia del repositorio (el checkout necesita fetch-depth: 0)" >&2
        exit 1
    fi
    echo "sombras de la cátedra: se saltea, falta la historia del repositorio"
    exit 0
fi

rm -rf "$WORK"
mkdir -p "$WORK/sombras"
for nombre in Albert Alfred Audrey Eva Gustavo Marilyn; do
    git cat-file blob "$SOMBRAS:sharesg6/${nombre}share.bmp" > "$WORK/sombras/${nombre}share.bmp"
done
git cat-file blob "$SECRETO:images/Tucuman.bmp" > "$WORK/Tucuman.bmp"

"$SS" r "$WORK/recuperado.bmp" 6 "$WORK/sombras" 2> "$WORK/avisos.txt"
cat "$WORK/avisos.txt"
python3 bmp.py comparar "$WORK/Tucuman.bmp" "$WORK/recuperado.bmp"
[ "$(grep -c 'no pasa la verificación de paridad en' "$WORK/avisos.txt")" -eq 6 ] || { echo "faltan avisos de paridad" >&2; exit 1; }
grep -q 'se usaron igual' "$WORK/avisos.txt" || { echo "falta el aviso de bloques sin verificar" >&2; exit 1; }
echo "sombras de la cátedra: OK"

rm -rf "$WORK"
