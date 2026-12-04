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

Esto genera el ejecutable `ss`. `make test` distribuye y recupera un secreto generado al azar con k = 4, 5 y 6 y
verifica que la imagen recuperada sea igual a la original (necesita `python3`).

## Uso

```bash
./ss d secreto.bmp k directorio/
./ss r secreto.bmp k directorio/
./ss --help
```

- `d` distribuye la imagen `secreto.bmp` en las imágenes de `directorio/`. Las imágenes del directorio se modifican.
- `r` recupera el secreto a partir de las imágenes de `directorio/` y lo guarda en `secreto.bmp`.
- `k` es la cantidad mínima de sombras para recuperar el secreto y puede ser 4, 5 o 6.
- `directorio/` debe contener sólo archivos `.bmp`, al menos k, de 8 bits por píxel y del mismo tamaño que el secreto.
  n es la cantidad de imágenes del directorio.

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
- `tests/`: prueba de ida y vuelta.
- `docs/informe.pdf`: informe del trabajo.

## Estado

Trabajo práctico terminado, sin mantenimiento.

## Licencia

[MIT](LICENSE)
