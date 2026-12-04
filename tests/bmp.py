"""Utilidades para los tests: genera BMPs de 8 bits y compara sus pixeles.

    python3 bmp.py generar <archivo.bmp> <ancho> <alto> <semilla>
    python3 bmp.py comparar <a.bmp> <b.bmp>
"""
import random
import struct
import sys


def generar(path, width, height, seed):
    rng = random.Random(seed)
    palette = b"".join(bytes((g, g, g, 0)) for g in range(256))
    pixels = bytes(rng.randrange(256) for _ in range(width * height))
    offset = 14 + 40 + len(palette)
    file_header = struct.pack("<2sIHHI", b"BM", offset + len(pixels), 0, 0, offset)
    info_header = struct.pack("<IiiHHIIiiII", 40, width, height, 1, 8, 0, len(pixels), 2835, 2835, 256, 0)
    with open(path, "wb") as f:
        f.write(file_header + info_header + palette + pixels)


def pixeles(path):
    with open(path, "rb") as f:
        data = f.read()
    offset, = struct.unpack_from("<I", data, 10)
    width, height = struct.unpack_from("<ii", data, 18)
    return data[offset:offset + width * height]


def main():
    if sys.argv[1] == "generar":
        generar(sys.argv[2], int(sys.argv[3]), int(sys.argv[4]), int(sys.argv[5]))
    elif sys.argv[1] == "comparar":
        a, b = pixeles(sys.argv[2]), pixeles(sys.argv[3])
        if a != b:
            diff = sum(x != y for x, y in zip(a, b))
            sys.exit(f"{sys.argv[2]} y {sys.argv[3]} difieren en {diff} pixeles")


if __name__ == "__main__":
    main()
