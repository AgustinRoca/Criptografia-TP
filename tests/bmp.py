"""Utilidades para los tests: genera BMPs, compara sus pixeles y modifica sombras.

    python3 bmp.py generar <archivo.bmp> <ancho> <alto> <semilla>   (8 bits por pixel)
    python3 bmp.py generar24 <archivo.bmp> <ancho> <alto>           (24 bits por pixel)
    python3 bmp.py comparar <a.bmp> <b.bmp>
    python3 bmp.py sin-paridad <directorio> <k>    pone en 0 el bit de paridad de cada bloque, como en las sombras de la catedra
    python3 bmp.py alterar <sombra.bmp> <k>        cambia un bit de F(X) en cada bloque
"""
import os
import random
import struct
import sys


def escribir(path, width, height, bits, palette, pixels):
    offset = 14 + 40 + len(palette)
    file_header = struct.pack("<2sIHHI", b"BM", offset + len(pixels), 0, 0, offset)
    colors = len(palette) // 4
    info_header = struct.pack("<IiiHHIIiiII", 40, width, height, 1, bits, 0, len(pixels), 2835, 2835, colors, 0)
    with open(path, "wb") as f:
        f.write(file_header + info_header + palette + pixels)


def generar(path, width, height, seed):
    rng = random.Random(seed)
    palette = b"".join(bytes((g, g, g, 0)) for g in range(256))
    pixels = bytes(rng.randrange(256) for _ in range(width * height))
    escribir(path, width, height, 8, palette, pixels)


def generar24(path, width, height):
    row = (width * 3 + 3) // 4 * 4
    escribir(path, width, height, 24, b"", bytes(row * height))


def leer(path):
    with open(path, "rb") as f:
        data = bytearray(f.read())
    offset, = struct.unpack_from("<I", data, 10)
    width, height = struct.unpack_from("<ii", data, 18)
    return data, offset, width, height


def pixeles(path):
    data, offset, width, height = leer(path)
    return bytes(data[offset:offset + width * height])


def bloques(width, height, k):
    """Los pixeles de cada bloque de 2x2 que usa ss con este k, como en blockPixels de src/utils.c."""
    for block in range(-(-width * height // k)):
        row, column = divmod(2 * block, width)
        top = width * (height - 1 - 2 * row) + column
        bottom = width * (height - 2 - 2 * row) + column
        yield top, top + 1, bottom, bottom + 1


def modificar(path, k, cambio):
    data, offset, width, height = leer(path)
    for block in bloques(width, height, k):
        cambio(data, [offset + pixel for pixel in block])
    with open(path, "wb") as f:
        f.write(data)


def sin_paridad(data, block):
    data[block[3]] &= 0xFB  # bit 2 de U


def alterar(data, block):
    data[block[1]] ^= 0x01  # bit 0 de W, que es el bit 5 de F(X)


def main():
    if sys.argv[1] == "generar":
        generar(sys.argv[2], int(sys.argv[3]), int(sys.argv[4]), int(sys.argv[5]))
    elif sys.argv[1] == "generar24":
        generar24(sys.argv[2], int(sys.argv[3]), int(sys.argv[4]))
    elif sys.argv[1] == "comparar":
        a, b = pixeles(sys.argv[2]), pixeles(sys.argv[3])
        if a != b:
            diff = sum(x != y for x, y in zip(a, b)) + abs(len(a) - len(b))
            sys.exit(f"{sys.argv[2]} y {sys.argv[3]} difieren en {diff} pixeles")
    elif sys.argv[1] == "sin-paridad":
        for name in sorted(os.listdir(sys.argv[2])):
            modificar(os.path.join(sys.argv[2], name), int(sys.argv[3]), sin_paridad)
    elif sys.argv[1] == "alterar":
        modificar(sys.argv[2], int(sys.argv[3]), alterar)
    else:
        sys.exit(f"Comando desconocido: {sys.argv[1]}")


if __name__ == "__main__":
    main()
