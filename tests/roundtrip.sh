#!/bin/sh
# Distribuye secretos aleatorios en sombras y verifica que se recuperan igual, que la verificacion de paridad
# descarta sombras alteradas y que las entradas invalidas fallan sin modificar las portadoras.
set -e

cd "$(dirname "$0")"
SS=../ss
WORK=tmp

# preparar <ancho> <alto> <n> <semilla>: un secreto y n portadoras al azar en $WORK
preparar() {
    rm -rf "$WORK"
    mkdir -p "$WORK/sombras"
    python3 bmp.py generar "$WORK/secreto.bmp" "$1" "$2" "$4"
    i=1
    while [ "$i" -le "$3" ]; do
        python3 bmp.py generar "$WORK/sombras/sombra$i.bmp" "$1" "$2" "$(($4 * 100 + i))"
        i=$((i + 1))
    done
}

error() {
    echo "$1" >&2
    exit 1
}

# falla <descripcion> <comando...>: el comando tiene que terminar con error y sin modificar las portadoras
falla() {
    descripcion=$1
    shift
    antes=$(cksum "$WORK"/sombras/*)
    if "$@" 2> "$WORK/error.txt"; then
        error "$descripcion: tendría que haber fallado"
    fi
    [ "$(cksum "$WORK"/sombras/*)" = "$antes" ] || error "$descripcion: modificó las portadoras"
    echo "$descripcion: falla ($(head -n 1 "$WORK/error.txt"))"
}

# 1. Ida y vuelta. 40x30 tiene 1200 pixeles, divisible por 4, 5 y 6. En 44x26 (1144 pixeles) el ultimo
#    bloque del secreto queda incompleto con k = 5 y 6
for medidas in "40 30" "44 26"; do
    for k in 4 5 6; do
        set -- $medidas
        n=$((k + 2))
        preparar "$1" "$2" "$n" "$k"
        "$SS" d "$WORK/secreto.bmp" "$k" "$WORK/sombras"
        "$SS" r "$WORK/recuperado.bmp" "$k" "$WORK/sombras" 2> "$WORK/avisos.txt"
        python3 bmp.py comparar "$WORK/secreto.bmp" "$WORK/recuperado.bmp"
        [ ! -s "$WORK/avisos.txt" ] || error "avisos inesperados: $(cat "$WORK/avisos.txt")"
        echo "${1}x$2 k=$k n=$n: OK"
    done
done

# 2. Sombras sin el bit de paridad, como las de la catedra: fallan la verificacion en la mitad de los bloques,
#    pero son correctas y se usan igual
preparar 40 30 4 7
"$SS" d "$WORK/secreto.bmp" 4 "$WORK/sombras"
python3 bmp.py sin-paridad "$WORK/sombras" 4
"$SS" r "$WORK/recuperado.bmp" 4 "$WORK/sombras" 2> "$WORK/avisos.txt"
python3 bmp.py comparar "$WORK/secreto.bmp" "$WORK/recuperado.bmp"
[ "$(grep -c 'no pasa la verificación de paridad en' "$WORK/avisos.txt")" -eq 4 ] || error "faltan avisos de paridad"
echo "sombras sin bit de paridad: OK"

# 3. Una sombra alterada: con n > k se descarta y el secreto sale igual; con n = k se usa y hay un aviso
preparar 40 30 6 8
"$SS" d "$WORK/secreto.bmp" 4 "$WORK/sombras"
python3 bmp.py alterar "$WORK/sombras/sombra1.bmp" 4
"$SS" r "$WORK/recuperado.bmp" 4 "$WORK/sombras" 2> "$WORK/avisos.txt"
python3 bmp.py comparar "$WORK/secreto.bmp" "$WORK/recuperado.bmp"
grep -q 'sombra1.bmp" no pasa la verificación de paridad en 300 de 300 bloques' "$WORK/avisos.txt" \
    || error "falta el aviso de la sombra alterada: $(cat "$WORK/avisos.txt")"
if grep -q 'se usaron igual' "$WORK/avisos.txt"; then
    error "con n > k no tendría que usar la sombra alterada"
fi
rm "$WORK/sombras/sombra5.bmp" "$WORK/sombras/sombra6.bmp"
"$SS" r "$WORK/recuperado.bmp" 4 "$WORK/sombras" 2> "$WORK/avisos.txt"
grep -q 'en 300 de 300 bloques no hay 4 sombras que pasen la verificación de paridad; se usaron igual' "$WORK/avisos.txt" \
    || error "falta el aviso de n = k: $(cat "$WORK/avisos.txt")"
echo "sombra alterada: OK"

# 4. Entradas invalidas. Las portadoras de otro tamaño o formato van al final del directorio, para que una
#    implementacion que valida mientras escribe ya haya modificado las anteriores
preparar 40 30 6 9
python3 bmp.py generar "$WORK/sombras/zz.bmp" 20 30 1
falla "portadora de otro tamaño" "$SS" d "$WORK/secreto.bmp" 4 "$WORK/sombras"
rm "$WORK/sombras/zz.bmp"
python3 bmp.py generar24 "$WORK/sombras/zz.bmp" 40 30
falla "portadora de 24 bits" "$SS" d "$WORK/secreto.bmp" 4 "$WORK/sombras"
rm "$WORK/sombras/zz.bmp"
python3 bmp.py generar "$WORK/ancho.bmp" 42 30 1
falla "ancho no múltiplo de 4" "$SS" d "$WORK/ancho.bmp" 4 "$WORK/sombras"
falla "k no numérico" "$SS" d "$WORK/secreto.bmp" 4x "$WORK/sombras"
falla "k fuera de rango" "$SS" d "$WORK/secreto.bmp" 3 "$WORK/sombras"
falla "secreto inexistente" "$SS" d "$WORK/no-existe.bmp" 4 "$WORK/sombras"

rm -rf "$WORK"
