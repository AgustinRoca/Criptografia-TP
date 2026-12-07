# Criptografia-TP

Trabajo práctico de Criptografía y Seguridad (ITBA, primer cuatrimestre de 2021, grupo 6), escrito en C.

Implementa el esquema de secreto compartido (k, n) de Shamir sobre imágenes BMP de 8 bits por píxel: la imagen secreta
se divide en bloques de k píxeles, cada bloque se toma como los coeficientes de un polinomio sobre GF(2^8) y su
evaluación se oculta en bloques de 2x2 píxeles de n imágenes portadoras (sombras). Con k cualesquiera de las sombras se
recupera la imagen. El informe está en `docs/informe.pdf`.

Autores: Agustín Roca ([@AgustinRoca](https://github.com/AgustinRoca)), Ignacio Mendez
([@ignmendez-99](https://github.com/ignmendez-99)) y [@gbarbieripederiva](https://github.com/gbarbieripederiva).

## Compilar

Hace falta Linux o macOS, gcc o clang con soporte de C11 y `make`. El Makefile compila con AddressSanitizer.

```bash
make
```

Esto genera el ejecutable `ss`. `make test` (necesita `python3`) corre dos pruebas:

- `tests/roundtrip.sh` distribuye y recupera secretos generados al azar con k = 4, 5 y 6, también con tamaños que no
  son múltiplo de k. Prueba además sombras sin el bit de paridad, una sombra alterada y entradas inválidas, que tienen
  que fallar sin modificar las portadoras.
- `tests/catedra.sh` recupera el secreto de las sombras que dio la cátedra (k = 6) y lo compara con `Tucuman.bmp`, el
  secreto que se recuperó en 2021. Ambos se sacan de la historia del repositorio; sin la historia, la prueba se saltea.

## Uso

```bash
./ss d secreto.bmp k directorio/
./ss r secreto.bmp k directorio/
./ss --help
```

- `d` distribuye la imagen `secreto.bmp` en las imágenes de `directorio/`. Las imágenes del directorio se modifican.
- `r` recupera el secreto a partir de las imágenes de `directorio/` y lo guarda en `secreto.bmp`.
- `k` es la cantidad mínima de sombras para recuperar el secreto y puede ser 4, 5 o 6.
- `directorio/` debe contener sólo archivos `.bmp`, al menos k (y a lo sumo 256 para `d`), del mismo tamaño que el
  secreto. n es la cantidad de imágenes del directorio.

Todas las imágenes tienen que ser BMP de 8 bits por píxel, sin comprimir, con el ancho múltiplo de 4 y el alto par, y
con las filas de abajo hacia arriba (alto positivo), que es lo habitual. Si alguna no cumple, `ss` termina con error y
no modifica ninguna portadora.

Cada bloque de cada sombra guarda un bit de paridad de F(X). Al recuperar, cada bloque se calcula con las primeras k
sombras, en orden alfabético, que pasan esa verificación; si una sombra no la pasa en algún bloque, se avisa por
stderr. Si en un bloque no hay k sombras que la pasen, se usan igual las que no y se avisa que el secreto puede no ser
correcto. Las sombras que dio la cátedra no traen el bit de paridad, así que fallan la verificación en
alrededor de la mitad de los bloques y se recuperan con ese aviso.

Ejemplo, con una imagen de 280x440 y sus portadoras en `color280x440/`:

```bash
./ss d Albert.bmp 4 color280x440/
./ss r secreto.bmp 4 color280x440/
```

## Estructura

- `src/main.c`: validación de parámetros.
- `src/distribuir.c`, `src/recuperar.c`: distribución y recuperación del secreto.
- `src/galois2_8.c`: aritmética en GF(2^8) con el polinomio x^8 + x^6 + x^5 + x + 1.
- `src/utils.c`: lectura y escritura de BMP y manejo de directorios.
- `tests/`: pruebas (ver Compilar).
- `docs/informe.pdf`: informe del trabajo.

## Estado

Trabajo práctico terminado, sin mantenimiento.

## Licencia

[MIT](LICENSE)
