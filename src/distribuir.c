#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include "headers/utils.h"
#include "headers/distribuir.h"
#include "headers/galois2_8.h"

// Funciones auxiliares
static byte_t evaluatePolynomial(const byte_t * coefficients, size_t k, byte_t x);
static int contains(byte_t ** bytes, byte_t byte, size_t blockNumber, size_t filesQty);

void distribuir(const char * nombreImagenSecreta, size_t k, const char *nombreDirectorio) {
    FILE * imagenSecreta = fopen(nombreImagenSecreta, "rb");
    if(imagenSecreta == NULL) {
        if(errno == ENOENT) {
            fprintf(stderr, "El archivo \"%s\" no existe\n", nombreImagenSecreta);
        } else {
            perror(nombreImagenSecreta);
        }
        exit(EXIT_FAILURE);
    }
    bmp_header_t secretHeader;
    if(!readBmpHeader(imagenSecreta, nombreImagenSecreta, &secretHeader)) {
        exit(EXIT_FAILURE);
    }

    // Bloques de k pixeles del secreto. Si la cantidad de pixeles no es multiplo de k, el ultimo se completa con ceros
    size_t pixelsQty = secretHeader.width * secretHeader.height;
    size_t cantidadDeBloques = (pixelsQty + k - 1) / k;
    byte_t * secreto = calloc(cantidadDeBloques * k, sizeof(*secreto));
    if(secreto == NULL) {
        perror("calloc");
        exit(EXIT_FAILURE);
    }
    fseek(imagenSecreta, secretHeader.offset, SEEK_SET);
    if(fread(secreto, 1, pixelsQty, imagenSecreta) != pixelsQty) {
        fprintf(stderr, "No se pudieron leer los pixeles de \"%s\"\n", nombreImagenSecreta);
        exit(EXIT_FAILURE);
    }
    fclose(imagenSecreta);

    // Obtengo las imagenes de camuflaje, y las verifico todas antes de modificar alguna
    size_t filesQty;
    char ** paths = getFilePathsInDirectory(nombreDirectorio, &filesQty);
    FILE ** files = openFiles(paths, filesQty, "r+b");
    bmp_header_t * headers = malloc(filesQty * sizeof(*headers));
    if(headers == NULL) {
        perror("malloc");
        exit(EXIT_FAILURE);
    }
    for (size_t fileNumber = 0; fileNumber < filesQty; fileNumber++) {
        if(!readBmpHeader(files[fileNumber], paths[fileNumber], &headers[fileNumber])) {
            exit(EXIT_FAILURE);
        }
        if(headers[fileNumber].width != secretHeader.width || headers[fileNumber].height != secretHeader.height) {
            fprintf(stderr, "\"%s\" mide %zux%zu, pero el secreto mide %zux%zu\n", paths[fileNumber],
                    headers[fileNumber].width, headers[fileNumber].height, secretHeader.width, secretHeader.height);
            exit(EXIT_FAILURE);
        }
    }

    byte_t ** usedX = malloc(filesQty * sizeof(*usedX));
    if(usedX == NULL) {
        perror("malloc");
        exit(EXIT_FAILURE);
    }
    for (size_t fileNumber = 0; fileNumber < filesQty; fileNumber++)
    {
        usedX[fileNumber] = malloc(cantidadDeBloques * sizeof(**usedX));
        if(usedX[fileNumber] == NULL) {
            perror("malloc");
            exit(EXIT_FAILURE);
        }
    }

    for (size_t camuflageFile = 0; camuflageFile < filesQty; camuflageFile++) {
        const bmp_header_t * header = &headers[camuflageFile];
        byte_t ** camuflageBlocks = getTopLeftBlocks(files[camuflageFile], header, cantidadDeBloques);
        for (size_t blockNumber = 0; blockNumber < cantidadDeBloques; blockNumber++) {
            // X tiene que ser distinto en cada sombra: si otra ya lo uso, tomo el siguiente libre (despues de 255 viene 0).
            // main limita las sombras a 256, asi que siempre hay uno libre
            byte_t x = camuflageBlocks[blockNumber][0];
            while(contains(usedX, x, blockNumber, camuflageFile)) {
                x++;
            }
            usedX[camuflageFile][blockNumber] = x; // Guardo que X usé

            byte_t fx = evaluatePolynomial(secreto + blockNumber * k, k, x);
            byte_t modifiedBlock[4];
            modifiedBlock[0] = x;
            modifiedBlock[1] = (camuflageBlocks[blockNumber][1] & 0xF8) | (fx >> 5);          // Bits 7 a 5 de F(X)
            modifiedBlock[2] = (camuflageBlocks[blockNumber][2] & 0xF8) | ((fx >> 2) & 0x07); // Bits 4 a 2
            modifiedBlock[3] = (camuflageBlocks[blockNumber][3] & 0xF8) | (parity(fx) << 2) | (fx & 0x03); // Paridad y bits 1 y 0

            size_t pixels[4];
            blockPixels(header->width, header->height, blockNumber, pixels);
            for (size_t i = 0; i < 4; i++) {
                setPixel(files[camuflageFile], header->offset, pixels[i], modifiedBlock[i]);
            }
        }

        freeBlocks(camuflageBlocks, cantidadDeBloques);
    }

    for (size_t fileNumber = 0; fileNumber < filesQty; fileNumber++)
    {
        free(usedX[fileNumber]);
    }
    free(usedX);
    free(headers);
    closeFiles(files, filesQty);
    freeFilePaths(paths, filesQty);
    free(secreto);
}

// P(x) = coefficients[0] + coefficients[1] x + ... + coefficients[k-1] x^(k-1), por Horner
static byte_t evaluatePolynomial(const byte_t * coefficients, size_t k, byte_t x){
    byte_t ans = 0;
    for (size_t degree = k; degree-- > 0; ) {
        ans = sum(multiply(ans, x), coefficients[degree]);
    }
    return ans;
}

static int contains(byte_t ** bytes, byte_t byte, size_t blockNumber, size_t filesQty){
    for (size_t fileNumber = 0; fileNumber < filesQty; fileNumber++)
    {
        if(bytes[fileNumber][blockNumber] == byte){
            return 1;
        }
    }
    return 0;
}
